/*********************************************************************************************************
*
*    Copyright © 2022 MetaX Integrated Circuits (Shanghai) Co., Ltd. All Rights Reserved.
*
*    The information presented in this software and associated documentation files (hereinafter
*    collectively referred to as "Software") belongs to MetaX Integrated Circuits (Shanghai) Co., Ltd.
*    and/or its affiliates (hereinafter collectively referred to as "MetaX"). Without prior written
*    permission from MetaX, no entity or individual has the right to obtain a copy of this Software
*    to deal in the Software, including but not limited to use, copy, modify, merge, publish,
*    distribute, sublicense, and/or sell copies of the Software or substantial portions of the Software.
*
*    The Software is provided for reference only, without warranty of any kind, either express or
*    implied, including but not limited to the warranty of merchantability, fitness for any purpose
*    and/or noninfringement. In no case shall MetaX be liable for any claim, damage or other
*    liability arising from, out of or in connection with the Software. 
* 
*    MetaX reserves the right, at its sole discretion, to change, modify, add or remove portions of 
*    the Software, at any time. MetaX reserves all the right for the final explanation. 
* 
*    MetaX, 沐曦, and other MetaX icons are trademarks of MetaX Integrated Circuits (Shanghai) 
* 
*******************************************************************************************************/
#ifndef __METAX_SIGLETON_HPP__
#define __METAX_SIGLETON_HPP__
#include <cstddef>
namespace mis_cpu_engin
{
template <typename T>
class SingletonFactory
{
    public:
    template<typename... Args>
    static T *instance(Args &&... args)
    {
        T *single = new T(std::forward<Args>(args)...);
        return single;
    }
};

template <typename T, typename MANA = SingletonFactory<T>>
class Singleton
{
private:
    Singleton(const Singleton &);
    const Singleton &operator=(const Singleton &);

    protected:
    static T *_singleton;
    Singleton(void)
    {
    }

    ~Singleton(void)
    {
    }

    public:
    static __inline void DelInstance(void)
    {
        if (NULL != _singleton) {
            delete _singleton;
        }
    }
    template<class... Args>
    static __inline T *Instance(Args &&... args)
    {
        if (!_singleton) {
            _singleton = MANA::instance(std::forward<Args>(args)...);
        }
        return _singleton;
    }

    static __inline T *GetInstance(void)
    {
        return _singleton;
    }
};

template <typename T, typename MANA>
T *Singleton<T, MANA>::_singleton = 0;

}  // namespace maca
#endif
