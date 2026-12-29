#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>

struct Parser {
    const char* begin;
    const char* current;
    const char* end;
};

static PyObject* parseError(const Parser& parser, const char* message) {
    PyErr_Format(PyExc_ValueError, "%s (%s %zd)", message, "байт",
                 static_cast<Py_ssize_t>(parser.current - parser.begin));
    return nullptr;
}

static void skipSpaces(Parser& parser) {
    while (parser.current < parser.end &&
           (*parser.current == ' ' || *parser.current == '\t' ||
            *parser.current == '\n' || *parser.current == '\r')) {
        ++parser.current;
    }
}

static bool consume(Parser& parser, char symbol) {
    skipSpaces(parser);
    if (parser.current < parser.end && *parser.current == symbol) {
        ++parser.current;
        return true;
    }
    return false;
}

static bool readHex(Parser& parser, unsigned& code) {
    if (parser.end - parser.current < 4) {
        return false;
    }
    code = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned char symbol = *parser.current++;
        if (!std::isxdigit(symbol)) {
            return false;
        }
        int digit = std::isdigit(symbol) ? symbol - '0' : std::tolower(symbol) - 'a' + 10;
        code = code * 16 + digit;
    }
    return true;
}

static void appendUtf8(std::string& result, unsigned code) {
    if (code < 0x80) {
        result += static_cast<char>(code);
    } else if (code < 0x800) {
        result += static_cast<char>(0xC0 | (code >> 6));
        result += static_cast<char>(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        result += static_cast<char>(0xE0 | (code >> 12));
        result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        result += static_cast<char>(0xF0 | (code >> 18));
        result += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (code & 0x3F));
    }
}

static bool parseEscape(Parser& parser, std::string& result) {
    if (parser.current >= parser.end) {
        return false;
    }

    switch (*parser.current++) {
        case '"': result += '"'; return true;
        case '\\': result += '\\'; return true;
        case '/': result += '/'; return true;
        case 'b': result += '\b'; return true;
        case 'f': result += '\f'; return true;
        case 'n': result += '\n'; return true;
        case 'r': result += '\r'; return true;
        case 't': result += '\t'; return true;
        case 'u': break;
        default: return false;
    }

    unsigned code = 0;
    if (!readHex(parser, code)) {
        return false;
    }

    if (code >= 0xD800 && code <= 0xDBFF && parser.end - parser.current >= 6 &&
        parser.current[0] == '\\' && parser.current[1] == 'u') {
        const char* saved = parser.current;
        parser.current += 2;
        unsigned low = 0;
        if (!readHex(parser, low)) {
            return false;
        }
        if (low >= 0xDC00 && low <= 0xDFFF) {
            code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
        } else {
            parser.current = saved;
        }
    }

    appendUtf8(result, code);
    return true;
}

static PyObject* parseString(Parser& parser) {
    if (!consume(parser, '"')) {
        return parseError(parser, "Ожидалась строка в двойных кавычках");
    }

    std::string result;
    while (parser.current < parser.end) {
        char symbol = *parser.current;
        if (symbol == '"') {
            ++parser.current;
            return PyUnicode_DecodeUTF8(result.data(), result.size(), "surrogatepass");
        }
        if (static_cast<unsigned char>(symbol) < 0x20) {
            return parseError(parser, "Управляющий символ внутри строки");
        }

        ++parser.current;
        if (symbol != '\\') {
            result += symbol;
        } else if (!parseEscape(parser, result)) {
            return parseError(parser, "Неверная escape-последовательность");
        }
    }
    return parseError(parser, "Строка не закрыта");
}

static bool skipDigits(Parser& parser) {
    const char* start = parser.current;
    while (parser.current < parser.end &&
           std::isdigit(static_cast<unsigned char>(*parser.current))) {
        ++parser.current;
    }
    return parser.current != start;
}

static PyObject* parseNumber(Parser& parser) {
    const char* start = parser.current;
    bool is_float = false;

    if (parser.current < parser.end && *parser.current == '-') {
        ++parser.current;
    }

    if (parser.current < parser.end && *parser.current == '0') {
        ++parser.current;
    } else if (!skipDigits(parser)) {
        return parseError(parser, "Ожидалась строка или число");
    }

    if (parser.current < parser.end && *parser.current == '.') {
        ++parser.current;
        is_float = true;
        if (!skipDigits(parser)) {
            return parseError(parser, "Нет цифр после точки");
        }
    }

    if (parser.current < parser.end && (*parser.current == 'e' || *parser.current == 'E')) {
        ++parser.current;
        is_float = true;
        if (parser.current < parser.end && (*parser.current == '+' || *parser.current == '-')) {
            ++parser.current;
        }
        if (!skipDigits(parser)) {
            return parseError(parser, "Нет цифр в экспоненте");
        }
    }

    std::string number(start, parser.current);
    if (!is_float) {
        return PyLong_FromString(number.c_str(), nullptr, 10);
    }

    double value = PyOS_string_to_double(number.c_str(), nullptr, nullptr);
    if (value == -1.0 && PyErr_Occurred()) {
        return nullptr;
    }
    return PyFloat_FromDouble(value);
}

static PyObject* parseValue(Parser& parser) {
    skipSpaces(parser);
    if (parser.current < parser.end && *parser.current == '"') {
        return parseString(parser);
    }
    return parseNumber(parser);
}

static bool parsePair(Parser& parser, PyObject* dict) {
    PyObject* key = parseString(parser);
    if (key == nullptr) {
        return false;
    }

    if (!consume(parser, ':')) {
        Py_DECREF(key);
        parseError(parser, "Ожидалось ':'");
        return false;
    }

    PyObject* value = parseValue(parser);
    if (value == nullptr) {
        Py_DECREF(key);
        return false;
    }

    int status = PyDict_SetItem(dict, key, value);
    Py_DECREF(key);
    Py_DECREF(value);
    return status == 0;
}

static bool parseObject(Parser& parser, PyObject* dict) {
    if (!consume(parser, '{')) {
        parseError(parser, "Ожидалось '{'");
        return false;
    }

    if (!consume(parser, '}')) {
        do {
            if (!parsePair(parser, dict)) {
                return false;
            }
        } while (consume(parser, ','));

        if (!consume(parser, '}')) {
            parseError(parser, "Ожидалось ',' или '}'");
            return false;
        }
    }

    skipSpaces(parser);
    if (parser.current != parser.end) {
        parseError(parser, "Лишние данные после объекта");
        return false;
    }
    return true;
}

static PyObject* cjson_loads(PyObject*, PyObject* args) {
    const char* data = nullptr;
    Py_ssize_t size = 0;
    if (!PyArg_ParseTuple(args, "s#", &data, &size)) {
        return nullptr;
    }

    PyObject* dict = PyDict_New();
    if (dict == nullptr) {
        return nullptr;
    }

    Parser parser{data, data, data + size};
    if (!parseObject(parser, dict)) {
        Py_DECREF(dict);
        return nullptr;
    }
    return dict;
}

static bool dumpString(PyObject* object, std::string& result) {
    Py_ssize_t size = 0;
    const char* data = PyUnicode_AsUTF8AndSize(object, &size);
    if (data == nullptr) {
        return false;
    }

    result += '"';
    for (Py_ssize_t i = 0; i < size; ++i) {
        char symbol = data[i];
        switch (symbol) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (static_cast<unsigned char>(symbol) < 0x20) {
                    char buffer[7];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", symbol);
                    result += buffer;
                } else {
                    result += symbol;
                }
        }
    }
    result += '"';
    return true;
}

static bool dumpNumber(PyObject* object, std::string& result) {
    PyTypeObject* type = PyLong_Check(object) ? &PyLong_Type : &PyFloat_Type;
    PyObject* text = type->tp_repr(object);
    if (text == nullptr) {
        return false;
    }

    const char* data = PyUnicode_AsUTF8(text);
    if (data != nullptr) {
        result += data;
    }
    Py_DECREF(text);
    return data != nullptr;
}

static bool dumpValue(PyObject* value, std::string& result) {
    if (PyUnicode_Check(value)) {
        return dumpString(value, result);
    }
    if (!PyBool_Check(value) && (PyLong_Check(value) || PyFloat_Check(value))) {
        if (PyFloat_Check(value) && !std::isfinite(PyFloat_AS_DOUBLE(value))) {
            PyErr_SetString(PyExc_ValueError, "NaN и Infinity нельзя записать в JSON");
            return false;
        }
        return dumpNumber(value, result);
    }

    PyErr_Format(PyExc_TypeError, "%s: %s", "Неподдерживаемый тип значения", Py_TYPE(value)->tp_name);
    return false;
}

static PyObject* cjson_dumps(PyObject*, PyObject* args) {
    PyObject* dict = nullptr;
    if (!PyArg_ParseTuple(args, "O!", &PyDict_Type, &dict)) {
        return nullptr;
    }

    std::string result = "{";
    PyObject* key = nullptr;
    PyObject* value = nullptr;
    Py_ssize_t position = 0;

    while (PyDict_Next(dict, &position, &key, &value)) {
        if (!PyUnicode_Check(key)) {
            PyErr_SetString(PyExc_TypeError, "Ключ должен быть строкой");
            return nullptr;
        }
        if (result.size() > 1) {
            result += ", ";
        }
        if (!dumpString(key, result)) {
            return nullptr;
        }
        result += ": ";
        if (!dumpValue(value, result)) {
            return nullptr;
        }
    }

    result += '}';
    return PyUnicode_FromStringAndSize(result.data(), result.size());
}

static PyMethodDef cjson_methods[] = {
    {"loads", cjson_loads, METH_VARARGS, "Разбор JSON-объекта в dict"},
    {"dumps", cjson_dumps, METH_VARARGS, "Сериализация dict в JSON"},
    {nullptr, nullptr, 0, nullptr}
};

static PyModuleDef cjson_module = {
    PyModuleDef_HEAD_INIT, "cjson", "JSON на C API", -1, cjson_methods,
    nullptr, nullptr, nullptr, nullptr
};

PyMODINIT_FUNC PyInit_cjson() {
    return PyModule_Create(&cjson_module);
}
