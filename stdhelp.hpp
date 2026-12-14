/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file stdhelp.hpp
 * Helpers for STL.
 */
#pragma once
#ifndef __STDHELP_HPP__
#define __STDHELP_HPP__

#include <list>
#include <memory>

namespace stdhelp
{
    /**
     * Enumeration helper to prevent copying lists to get access to objects managed by
     * unique ptrs. Callers can modify the content of T, but not reassign the entry in 
     * the list to a different pointer.
     */
    template<
        typename T,
        typename P = std::unique_ptr<T>, 
        typename L = std::list<P>>
    class enumerable
    {
    public:
        class iterator
        {
        public:
            inline iterator(const typename L::iterator& it)
            :_it(it)
            {
            }

            inline iterator(const iterator& copy)
            : _it(copy._it)
            {
            }

            inline iterator(iterator&& move)
            : _it(std::move(move._it))
            {
            }

            iterator& operator=(iterator& copy)
            {
                _it = copy._it;
                return *this;
            }

            iterator& operator=(iterator&& move)
            {
                _it = std::move(move._it);
                return *this;
            }

            bool operator==(const iterator& other)
            {
                return _it == other._it;                
            }

            bool operator!=(const iterator& other)
            {
                return _it != other._it;
            }

            iterator& operator++()
            {
                ++_it;
                return *this;
            }

            iterator operator++(int)
            {
                return iterator(_it++);
            }

            T* operator*() const
            {
                return _it->get();
            }

            T* operator->() const
            {
                return _it->get();
            }
        
        private:
            typename L::iterator _it;
        };

        enumerable(L& source)
        : _source(source)
        {
        }

        enumerable(const enumerable& copy)
        : _source(copy._source)
        {
        }

        enumerable& operator=(const enumerable& copy)
        {
            _source = copy._source;
            return *this;
        }

        iterator begin()
        {
            return iterator(_source.begin());
        }

        iterator end()
        {
            return iterator(_source.end());
        }

        constexpr size_t size() const
        {
            return _source.size();
        }

    private:
        L& _source;
    };

    template<
        typename T,
        typename P = std::unique_ptr<T>, 
        typename L = std::list<P>>
    class const_enumerable
    {
    public:
        class iterator
        {
        public:
            iterator(const typename L::const_iterator& it)
            : _it(it)
            {
            }
        
            iterator(const iterator& copy)
            : _it(copy._it)
            {
            }

            iterator& operator=(const iterator& copy)
            {
                _it = copy._it;
                return *this;
            }

            iterator& operator++()
            {
                ++_it;
                return *this;
            }

            iterator operator++(int)
            {
                return iterator(_it++);
            }

            const T* operator*() const
            {
                return _it->get();
            }

            const T* operator->() const
            {
                return _it->get();
            }

            bool operator==(const iterator& other) const
            {
                return _it == other._it;
            }

            bool operator!=(const iterator& other) const
            {
                return _it != other._it;
            }

        private:
            typename L::const_iterator _it;
        };

        const_enumerable(const L& source)
        : _source(source)
        {
        }

        iterator begin()
        {
            return iterator(_source.cbegin());
        }

        iterator end()
        {
            return iterator(_source.cend());
        }

        constexpr size_t size() const
        {
            return _source.size();
        }

    private:
        const L& _source;
    };
}

#endif /* __STDHELP_HPP__ */