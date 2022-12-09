#pragma once
#include <type_traits>
#include "common/log.h"
using namespace std;
template<typename T>
class Optional {
    using data_t = typename aligned_storage<sizeof(T), alignment_of<T>::value>::type;
public:
    Optional(){}
    Optional(const T& v) {
        create(v);
    }
    Optional(const Optional& other) {
        if (other.IsInit()) {
            assign(other);
        }
    }
    ~Optional() {
        destroy();
    }

    template <class... Args>
    void Emplace(Args&&... args) {
        destroy();
        create(forward<Args>(args)...);
    }
    bool IsInit() const {
        return m_hasInit;
    }
    explicit operator bool() const {
        return IsInit();
    }

    T const& operator* () const {
        if (IsInit()) {
            return *((T*)(&m_data));
        }
        Errorf("option is not init");
    }

private:
    template <class... Args>
    void create(Args&&... args) {
        new (&m_data) T(forward<Args>(args)...);
        m_hasInit = true;
    }
    void destroy() {
        if (m_hasInit) {
            m_hasInit = false;
            ((T*)(&m_data))->~T();
        }
    }

    void assign(const Optional& other) {
        if (other.IsInit()) {
            copy(other.m_data);
            m_hasInit = true;
        } else {
            destroy();
        }
    }

    void copy (const data_t& val) {
        destroy();
        new (&m_data) T(*((T*)(&val)));
    }

private:
    bool m_hasInit = false;
    data_t m_data;
};
