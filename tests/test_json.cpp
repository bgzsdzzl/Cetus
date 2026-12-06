#undef NDEBUG
#include <cetus/json.h>
#include <cassert>
#include <cstring>
#include <cstdio>

int main() {
    const char* err = nullptr;
    CtJson v = ct_json_parse(R"({"a":1,"b":true,"c":"hi","d":null,"e":[1,2,3],"f":{"x":4.5},"g":"a\nb\t\"q\"\u0041"})", &err);
    assert(v != nullptr);
    assert(err == nullptr);
    assert(ct_json_type(v) == CT_JSON_OBJECT);
    assert(ct_json_size(v) == 7);
    assert(ct_json_number_value(ct_json_get(v, "a")) == 1.0);
    assert(ct_json_bool_value(ct_json_get(v, "b")) == 1);
    assert(std::strcmp(ct_json_string_value(ct_json_get(v, "c")), "hi") == 0);
    assert(ct_json_is_null(ct_json_get(v, "d")) == 1);
    CtJson e = ct_json_get(v, "e");
    assert(ct_json_type(e) == CT_JSON_ARRAY && ct_json_size(e) == 3);
    assert(ct_json_number_value(ct_json_at(e, 2)) == 3.0);
    assert(ct_json_number_value(ct_json_get(ct_json_get(v, "f"), "x")) == 4.5);
    // escapes
    const char* g = ct_json_string_value(ct_json_get(v, "g"));
    assert(g[0]=='a' && g[1]=='\n' && g[2]=='b' && g[3]=='\t' && g[4]=='"' && g[5]=='q' && g[6]=='"' && g[7]=='A');
    // keys
    assert(std::strcmp(ct_json_key_at(v, 0), "a") == 0);
    // serialize round-trip
    char* s = ct_json_serialize(v);
    assert(s != nullptr);
    CtJson v2 = ct_json_parse(s, nullptr);
    assert(v2 != nullptr && ct_json_size(v2) == 7);
    assert(ct_json_number_value(ct_json_at(ct_json_get(v2, "e"), 1)) == 2.0);
    ct_json_free_string(s);
    ct_json_free(v2);
    ct_json_free(v);

    // build
    CtJson o = ct_json_object();
    ct_json_set(o, "k", ct_json_number(42));
    ct_json_set(o, "k", ct_json_string("replaced")); // replace + free old
    assert(std::strcmp(ct_json_string_value(ct_json_get(o, "k")), "replaced") == 0);
    assert(ct_json_size(o) == 1);
    assert(ct_json_remove(o, "k") == 1);
    assert(ct_json_size(o) == 0);
    CtJson a = ct_json_array();
    ct_json_push(a, ct_json_number(1));
    ct_json_push(a, ct_json_string("x"));
    assert(ct_json_size(a) == 2);
    ct_json_free(a);
    ct_json_free(o);

    // error
    CtJson bad = ct_json_parse("{not json}", &err);
    assert(bad == nullptr && err != nullptr);
    bad = ct_json_parse("[1,2,", &err);
    assert(bad == nullptr && err != nullptr);
    // trailing
    bad = ct_json_parse("{} {}", &err);
    assert(bad == nullptr);
    // unicode escape
    CtJson u = ct_json_parse("\"\\u00e9\"", nullptr);
    assert(u != nullptr && ct_json_string_value(u)[0] == (char)0xC3 && ct_json_string_value(u)[1] == (char)0xA9);
    ct_json_free(u);

    // null safety
    assert(ct_json_parse(nullptr, nullptr) == nullptr);
    assert(ct_json_type(nullptr) == CT_JSON_NULL);
    assert(ct_json_size(nullptr) == 0);
    assert(ct_json_get(nullptr, "x") == nullptr);
    assert(ct_json_push(nullptr, ct_json_null()) == 0);
    ct_json_free(nullptr);

    std::printf("test_json OK\n");
    return 0;
}
