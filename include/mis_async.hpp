#ifndef MXST_ASYNC_HPP
#define MXST_ASYNC_HPP
#include "stdfx.hpp"
#include "threadpool.hpp"
#include "threadpooltime.hpp"
#define  ADDTHREADPOOLGAP 4
namespace mis_cpu_engin{

class mis_Async{
public:
    static void SetAsyncMaxNb(int tnb);
    static void IncTimeQueThreadNb(int nb);
    template <class Function, class... Arguments>
    static void Async(Function && function, Arguments &&... arguments)
    {
        g_mis_ThreadPool.AddTask(std::forward<Function>(function),std::forward<Arguments>(arguments)...);
        if(g_mis_ThreadPool.GetNeedRunTaskNum()>=ADDTHREADPOOLGAP && g_mis_ThreadPool.ThreadCount()< g_maxthreadnb.load())
        {
            g_mis_ThreadPool.AddThreads(1);
        }
    }

    template <class Function, class... Arguments>
    static auto AsyncRet(Function && function, Arguments &&... arguments)
    -> std::future<typename std::result_of<Function(Arguments...)>::type>
    {
        if(g_mis_ThreadPool.GetNeedRunTaskNum()>=ADDTHREADPOOLGAP && g_mis_ThreadPool.ThreadCount()< g_maxthreadnb.load())
        {
            g_mis_ThreadPool.AddThreads(1);
        }
        return g_mis_ThreadPool.AddWork(std::forward<Function>(function),std::forward<Arguments>(arguments)...);
    }
    template <class Function, class... Arguments>
    static void AsyncTime(int64_t && ntime,Function && function, Arguments &&... arguments)
    {
        g_mis_TimeQueThreadPool.AddTimeWork(ntime,std::forward<Function>(function),std::forward<Arguments>(arguments)...);
    }
protected:
    static ThreadPool g_mis_ThreadPool;
    static std::atomic<int> g_maxthreadnb;
    static ThreadPool_Time g_mis_TimeQueThreadPool;
};



}

#endif