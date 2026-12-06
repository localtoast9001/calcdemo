#include "stdhelp.hpp"
#include <iostream>

using namespace std;
using namespace stdhelp;

class foo
{
public:
    int value;

    foo(int v) : value(v) {}
private:
    foo(const foo& copy) = delete;
    foo& operator=(const foo& copy) = delete;
};

int main()
{
    list<unique_ptr<int>> source;

    source.push_back(
        std::move(make_unique<int>(1)));
    source.push_back(
        std::move(make_unique<int>(2)));
    source.push_back(
        std::move(make_unique<int>(3)));
    source.push_back(
        std::move(make_unique<int>(4)));
    source.push_back(
        std::move(make_unique<int>(5)));        

    enumerable<int> e1(source);
    bool ok = true;
    do
    {    
        int i = 1;
        for (int* v : e1)
        {
            if (*v != i++)
            {
                ok = false;
                cerr << "expected " << i - 1 << ", actual " << *v << endl;
                break;
            }
        }

        if (!ok)
        {
            break;
        }

        for (auto& ptr : source)
        {
            if (!ptr)
            {
                ok = false;
                cerr << "original list was modified." << endl;
                break;
            }
        }

        if (!ok)
        {
            break;
        }

        auto e2 = e1;
        for (auto it = e2.begin(); it != e2.end(); it++)
        {
            if (*it == nullptr)
            {
                ok = false;
                cerr << "unexpected null." << endl;
                break;
            }

            int* v = *it;
            ++*v;
            cout << *v << endl;
        }

        if (!ok)
        {
            break;
        }

        const_enumerable<int> ce1(source);
        i = 2;
        for (auto it = ce1.begin(); it != ce1.end(); ++it)
        {
            auto v = *it;
            if (*v != i++)
            {
                ok = false;
                cerr << "expected " << i - 1 << " actual " << *v << endl;
                break;
            }
        }

        list<unique_ptr<foo>> foo_list;
        foo_list.push_back(make_unique<foo>(5));

        enumerable<foo> fe1(foo_list);
        for (auto v : fe1)
        {
            if (v->value != 5)
            {
                ok = false;
                break;
            }
        }

    } while (false);

    return ok ? 0 : 1;
}