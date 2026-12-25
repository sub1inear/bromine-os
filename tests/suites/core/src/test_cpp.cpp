/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include <algorithm>
#include <any>
#include <array>
#include <atomic>
#include <charconv>
#include <cstring>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <new>
#include <numeric>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typeinfo>
#include <unordered_map>
#include <variant>
#include <vector>

#define VECTOR_ELEMENTS 100000
#define HUGE_ARRAY ((std::size_t)512 * 1024 * 1024)
#define RECURSION_DEPTH 20

namespace suite
{

static int live_guards = 0;

struct raii_guard
{
    raii_guard() { live_guards++; }
    ~raii_guard() { live_guards--; }
};

[[gnu::noinline]] static int throw_deep(int depth)
{
    raii_guard guard;
    if (depth == 0)
    {
        throw std::logic_error("deep");
    }
    return throw_deep(depth - 1) + 1;
}

struct base
{
    virtual ~base() = default;
    virtual int id() const { return 1; }
};

struct derived : base
{
    int id() const override { return 2; }
};

struct other : base
{
};

struct mixin
{
    virtual ~mixin() = default;
    int tag = 77;
};

struct multi : derived, mixin
{
};

struct throwing_member
{
    throwing_member() { throw std::runtime_error("member"); }
};

struct holder
{
    raii_guard first;
    throwing_member second;
};

static std::atomic<int> static_constructions{0};

struct slow_static
{
    slow_static()
    {
        static_constructions++;
        pros::delay(20);
    }
};

static slow_static &get_slow_static()
{
    static slow_static instance;
    return instance;
}

void test_cpp()
{
    begin("cpp");

    bool caught = false;
    try
    {
        throw std::runtime_error("bromine");
    }
    catch (const std::runtime_error &e)
    {
        caught = strcmp(e.what(), "bromine") == 0;
    }
    check(caught, "throw_catch");

    caught = false;
    try
    {
        (void)std::stoi("not a number");
    }
    catch (const std::invalid_argument &)
    {
        caught = true;
    }
    check(caught, "libstdcxx_throw_stoi");

    caught = false;
    try
    {
        std::vector<int> v(3);
        (void)v.at(10);
    }
    catch (const std::out_of_range &)
    {
        caught = true;
    }
    check(caught, "vector_at_out_of_range");

    caught = false;
    try
    {
        throw 42;
    }
    catch (...)
    {
        caught = true;
    }
    check(caught, "catch_all_int");

    live_guards = 0;
    caught = false;
    try
    {
        throw_deep(RECURSION_DEPTH);
    }
    catch (const std::logic_error &)
    {
        caught = true;
    }
    check(caught && live_guards == 0, "unwind_runs_destructors",
          "(%d left alive)", live_guards);

    int rethrown = 0;
    try
    {
        try
        {
            throw std::domain_error("inner");
        }
        catch (const std::exception &)
        {
            rethrown++;
            throw;
        }
    }
    catch (const std::domain_error &)
    {
        rethrown++;
    }
    check(rethrown == 2, "rethrow");

    std::exception_ptr carried;
    pros::Task thrower(
        [&]
        {
            try
            {
                throw std::overflow_error("from task");
            }
            catch (...)
            {
                carried = std::current_exception();
            }
        });
    thrower.join();
    caught = false;
    try
    {
        if (carried)
        {
            std::rethrow_exception(carried);
        }
    }
    catch (const std::overflow_error &e)
    {
        caught = strcmp(e.what(), "from task") == 0;
    }
    check(caught, "exception_ptr_across_tasks");

    live_guards = 0;
    caught = false;
    try
    {
        holder h;
    }
    catch (const std::runtime_error &)
    {
        caught = true;
    }
    check(caught && live_guards == 0, "constructor_throw_cleans_members");

    caught = false;
    try
    {
        char *volatile p = new char[HUGE_ARRAY];
        p[0] = 1;
        delete[] p;
    }
    catch (const std::bad_alloc &)
    {
        caught = true;
    }
    check(caught, "new_throws_bad_alloc");
    char *nothrow = new (std::nothrow) char[HUGE_ARRAY];
    check(nothrow == nullptr, "nothrow_new_returns_null");
    delete[] nothrow;

    derived d;
    base &as_base = d;
    check(as_base.id() == 2, "virtual_dispatch");
    check(typeid(as_base) == typeid(derived), "typeid", "(%s)",
          typeid(as_base).name());
    check(dynamic_cast<derived *>(&as_base) != nullptr &&
              dynamic_cast<other *>(&as_base) == nullptr,
          "dynamic_cast");
    caught = false;
    try
    {
        (void)dynamic_cast<other &>(as_base);
    }
    catch (const std::bad_cast &)
    {
        caught = true;
    }
    check(caught, "dynamic_cast_reference_bad_cast");
    multi m;
    base *mb = &m;
    mixin *mm = dynamic_cast<mixin *>(mb);
    check(mm && mm->tag == 77, "cross_cast_multiple_inheritance");

    std::vector<int> big(VECTOR_ELEMENTS);
    std::iota(big.begin(), big.end(), 0);
    long long sum = std::accumulate(big.begin(), big.end(), 0LL);
    check(sum == (long long)VECTOR_ELEMENTS * (VECTOR_ELEMENTS - 1) / 2,
          "vector_100k");
    std::reverse(big.begin(), big.end());
    std::sort(big.begin(), big.end());
    check(std::is_sorted(big.begin(), big.end()), "sort");

    std::map<std::string, int> ordered{{"b", 2}, {"a", 1}, {"c", 3}};
    check(ordered.begin()->first == "a" && ordered.size() == 3, "map");
    std::unordered_map<int, std::string> hashed;
    for (int k = 0; k < 1000; k++)
    {
        hashed[k] = std::to_string(k);
    }
    check(hashed[999] == "999" && hashed.size() == 1000, "unordered_map");

    std::string s = "Bromine";
    s += " OS";
    check(s.substr(0, 7) == "Bromine" && s.find("OS") == 8 && s.size() == 10,
          "string");
    std::string_view view(s);
    check(view.starts_with("Bro") && view.ends_with("OS"), "string_view");

    std::function<int(int)> twice = [](int x) { return x * 2; };
    check(twice(21) == 42, "std_function");

    auto shared = std::make_shared<int>(5);
    std::weak_ptr<int> weak = shared;
    {
        auto copy = shared;
        check(shared.use_count() == 2, "shared_ptr_use_count");
    }
    shared.reset();
    check(weak.expired(), "weak_ptr_expired");
    bool deleted = false;
    {
        auto deleter = [&](int *p)
        {
            deleted = true;
            delete p;
        };
        std::unique_ptr<int, decltype(deleter)> owned(new int(3), deleter);
    }
    check(deleted, "unique_ptr_custom_deleter");

    std::optional<int> maybe;
    check(!maybe.has_value() && maybe.value_or(4) == 4, "optional");
    std::variant<int, std::string> var = std::string("text");
    bool visited = std::visit([](auto &&v) { return sizeof(v) > 0; }, var);
    check(visited && std::holds_alternative<std::string>(var), "variant_visit");
    std::any anything = 3.5;
    check(std::any_cast<double>(anything) == 3.5, "any");

    std::ostringstream out;
    out.precision(3);
    out << std::fixed << 2.0 / 3.0 << " " << 42 << " " << std::hex << 255;
    check(out.str() == "0.667 42 ff", "ostringstream", "(\"%s\")",
          out.str().c_str());
    std::istringstream in("7 8.5 word");
    int iv = 0;
    double dv = 0;
    std::string sv;
    in >> iv >> dv >> sv;
    check(iv == 7 && dv == 8.5 && sv == "word", "istringstream");

    char chars[32];
    auto result = std::to_chars(chars, chars + sizeof chars, 3.25);
    *result.ptr = '\0';
    check(result.ec == std::errc() && strcmp(chars, "3.25") == 0,
          "to_chars_double", "(\"%s\")", chars);
    double parsed = 0;
    std::from_chars("6.5", "6.5" + 3, parsed);
    check(parsed == 6.5, "from_chars_double");

    std::atomic<long long> wide{0};
    wide.fetch_add(1LL << 40);
    check(wide.load() == (1LL << 40), "atomic_64bit");

    std::array<int, 4> arr{4, 3, 2, 1};
    std::sort(arr.begin(), arr.end());
    check(arr[0] == 1 && arr[3] == 4, "array");

    std::cout << "INFO  cpp.iostream_cout  (this line comes from std::cout)"
              << std::endl;
    std::cerr << "INFO  cpp.iostream_cerr  (this line comes from std::cerr)"
              << std::endl;

    static_constructions = 0;
    get_slow_static();
    get_slow_static();
    check(static_constructions.load() == 1, "static_local_init_once", "(%d)",
          static_constructions.load());
}

} // namespace suite
