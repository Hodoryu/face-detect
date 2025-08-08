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
#pragma once
#include <mutex>
//namespace maca{
template<typename ObjType>
class ObjectPool {
public:
	ObjectPool()
	{
	}
	virtual ~ObjectPool()
	{
		for (auto obj : m_CachePool) {
			free(obj);
		}
	}
public:
    template<typename T>
	using obj_unique_ptr = std::unique_ptr<T, std::function<void(T*)>>;
    template<typename T>
	using obj_shared_ptr = std::shared_ptr<T>;
    template<typename... Args>
    obj_shared_ptr<ObjType> CreateSharedObject(Args &&... args)
    {
        ObjType *pobj = createObj(std::forward<Args>(args)...);
        return obj_shared_ptr<ObjType>(pobj,
        [&](ObjType* obj) {
				this->releaseObj(obj);		
			});
    }
    template<typename... Args>
    obj_unique_ptr<ObjType> CreateUniquneObject(Args... args)
    {
        ObjType *pobj = createObj(args...);
        return obj_unique_ptr<ObjType>(pobj,
        [&](ObjType* obj) {
				this->releaseObj(obj);		
			});
    }
protected:
    template<typename... Args>
	ObjType* createObj(Args &&... args)
	{
		ObjType* pObj = nullptr;
		mcachmutex.lock();
		if (m_CachePool.size() == 0) {
			pObj = (ObjType*)malloc(sizeof(ObjType));
		}
		else {
			pObj = m_CachePool.back();
			m_CachePool.pop_back();
		}
		mcachmutex.unlock();
		new (pObj) ObjType(std::forward<Args>(args)...);
		return pObj;
	}
    void releaseObj(ObjType* pObj)
	{
		pObj->~ObjType();
		mcachmutex.lock();
		m_CachePool.push_back(pObj);
		mcachmutex.unlock();
    }
private:
    std::mutex mcachmutex; 
    std::vector<ObjType*> m_CachePool;
};
template<typename ObjType>
class ObjectPoolNoCons {
public:
	ObjectPoolNoCons():relefun(nullptr),initfun(nullptr)
	{
	}
	ObjectPoolNoCons(std::function<void(ObjType *)> inifun,std::function<void(ObjType *)> fun):initfun(inifun),relefun(fun)
	{
	}
	virtual ~ObjectPoolNoCons()
	{
		for (auto obj : m_CachePool) {
			if(relefun) relefun(obj);
			free(obj);
		}
	}
	template<typename T>
	using obj_shared_ptr = std::shared_ptr<T>;
	template<typename... Args>
    obj_shared_ptr<ObjType> CreateSharedObject(Args... args)
    {
        ObjType *pobj = createObj(args...);
        return obj_shared_ptr<ObjType>(pobj,
        [&](ObjType* obj) {
				this->releaseObj(obj);		
			});
    }
protected:
	template<typename... Args>
	ObjType* createObj(Args... args)
	{
		ObjType* pObj = nullptr;
		//mcachmutex.lock();
		std::lock_guard<std::mutex> locker(mcachmutex);
		if (m_CachePool.size() == 0) {
			pObj = (ObjType*)malloc(sizeof(ObjType));
			new (pObj) ObjType(args...);
			if(initfun) initfun(pObj);
		}
		else {
			pObj = m_CachePool.back();
			m_CachePool.pop_back();
			new (pObj) ObjType(args...);
		}
		return pObj;
		//return pObj;
	}
    void releaseObj(ObjType* pObj)
	{
		pObj->~ObjType();
		mcachmutex.lock();
		m_CachePool.push_back(pObj);
		mcachmutex.unlock();
    }
private:
    std::mutex mcachmutex; 
    std::vector<ObjType*> m_CachePool;
	std::function<void(ObjType *)> initfun;
	std::function<void(ObjType *)> relefun;
};
template<typename T>
class BufferPool{
public:
    BufferPool(){}
    BufferPool(size_t chunkzie):mchunkzie(chunkzie),block_chunnum(0){}
	BufferPool(size_t chunkzie,size_t chunknum):mchunkzie(chunkzie),block_chunnum(chunknum){

	}
	T *Malloc(size_t len)
	{
		auto it = m_CachePool.find(len);
		if(it != m_CachePool.end())
		{
			if(it->second.size()==0)
			{
				T* p=  (T*)malloc(len *sizeof(T));
				return p;
			}
			else
			{
				T* p = it->second.back();
				it->second.pop_back();
				return p;
			}
		}
		else
		{
			T* p=  (T*)malloc(len *sizeof(T));
			return p;
		}   	
	}
	void Free(T *p,size_t len)
	{
		auto it = m_CachePool.find(len);
		if(it != m_CachePool.end())
		{
			it->second.push_back(p);
		}
		else
		{
			m_CachePool.insert(std::make_pair(len,std::vector<T*>(1,p)));
		}
	}
private:
	size_t mchunkzie;
	size_t block_chunnum;
	std::map<size_t,std::vector<T*>> m_CachePool;
};

template<typename ObjType> 
class ObjPool_nocons{
public:
    ObjPool_nocons(){}
    virtual ~ObjPool_nocons()
	{
		for (auto obj : m_CachePool) {
			obj->~ObjType();
			free(obj);
		}
	}
	virtual void Clear()
	{
		mcachmutex.lock();
		for (auto obj : m_CachePool) {
			obj->~ObjType();
			free(obj);
		}
		m_CachePool.clear();
		mcachmutex.unlock();	
	}
    template<typename T>
	using obj_shared_ptr = std::shared_ptr<T>;
    template<typename... Args>
    obj_shared_ptr<ObjType> CreateSharedObject(Args... args)
    {
        ObjType *pobj = createObj(args...);
        return obj_shared_ptr<ObjType>(pobj,
        [&](ObjType* obj) {
				this->releaseObj(obj);		
			});
    };
protected:
    template<typename... Args>
	ObjType* createObj(Args... args)
	{
		ObjType* pObj = nullptr;
		std::lock_guard<std::mutex> locker(mcachmutex);
		if (m_CachePool.size() == 0) {
			pObj = (ObjType*)malloc(sizeof(ObjType));
			new (pObj) ObjType(args...);
		}
		else {
			pObj = m_CachePool.back();
			m_CachePool.pop_back();
			//new (pObj) ObjType(args...);
		}
		return pObj;
	}
    void releaseObj(ObjType* pObj)
	{
		//pObj->~ObjType();
		mcachmutex.lock();
		m_CachePool.push_back(pObj);
		mcachmutex.unlock();
    }
private:
    std::mutex mcachmutex; 
    std::vector<ObjType*> m_CachePool;
};

//}