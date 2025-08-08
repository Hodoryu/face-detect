#ifndef THREAD_POOL_H
#define THREAD_POOL_H
 
#include <vector>
#include <queue>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>
#include "objectpool.hpp"
 
namespace mis_cpu_engin
{
	//线程池,可以提交变参函数或拉姆达表达式的匿名函数执行,可以获取执行返回值
	//不支持类成员函数, 支持类静态成员函数或全局函数,Opteron()函数等
	class ThreadPool
	{
		
	private:
		using Task = std::function<void()>;
		std::mutex          m_Mutex;
		/** This is a list of jobs submitted to the thread pool.
		* This is the only place where the jobs are submitted.
		* Filled by AddWork, emptied by ThreadExecute. */
		struct  QueFun
		{
			/* data */
			QueFun(std::function<void()> fun):m_fun(fun)
			{
			}
			std::function<void()> m_fun;
		};
		//std::deque<std::function<void()>> m_WorkQueue;
		std::deque<std::shared_ptr<QueFun>> m_WorkQueue; 
 
		/** When a thread is idle, it is waiting on m_Condition.
		* AddWork signals it to resume a (random) thread. */
		std::condition_variable m_Condition;
 
		/** Vector to hold all thread handles.
		* Thread handles are used to delete (join) the threads. */
		std::vector<std::thread> m_Threads;
 
		/* Has destruction started? */
		std::atomic<bool> m_Stopping = false;
 
		/** The continuously running thread function */
		void ThreadExecute()
		{
			// plain pointer does not increase reference count
			while (!m_Stopping.load())
			{
				std::function<void()> task;
				{
					std::unique_lock<std::mutex> mutexHolder(m_Mutex);
					m_Condition.wait(mutexHolder,
						[this] { return m_Stopping.load() || !m_WorkQueue.empty(); });
					if (m_Stopping.load()&& m_WorkQueue.empty())
					{
						//线程需要退出
						return;
					}
					task = std::move(m_WorkQueue.front()->m_fun);
					m_WorkQueue.pop_front();
				}
				task();
			}
		}
		ObjectPool<QueFun> quefunpool;
	public:
		ThreadPool(){};
		ThreadPool(int thnb)
		{
			for (int i = 0; i < thnb; ++i)
			{
				m_Threads.emplace_back(std::thread(&ThreadPool::ThreadExecute,this));
			}
		}
		virtual ~ThreadPool()
		{
			m_Stopping.store(true);
			m_Condition.notify_all(); // 唤醒所有线程执行
			for (auto & m_Thread : m_Threads)
			{
				if (m_Thread.joinable())
					m_Thread.join();
			}
		}
		void AddThreads(int count)
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			m_Threads.reserve(m_Threads.size() + count);
			for (unsigned int i = 0; i < count; ++i)
			{
				m_Threads.emplace_back(std::thread(&ThreadPool::ThreadExecute,this));
			}
		}
		int GetNumberOfCurrentlyIdleThreads()
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			return int(m_Threads.size()) - int(m_WorkQueue.size()); // lousy approximation
		}
		size_t GetNeedRunTaskNum()
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			return 	m_WorkQueue.size();
		}
		// 提交一个任务
		// 调用.get()获取返回值会等待任务执行完,获取返回值
		template <class Function, class... Arguments>
		auto AddWork(Function && function, Arguments &&... arguments)
			-> std::future<typename std::result_of<Function(Arguments...)>::type>
		{
			if (m_Stopping.load())    // stop == true ??
				throw std::runtime_error("commit on ThreadPool is stopped.");
			using return_type = typename std::result_of<Function(Arguments...)>::type;
 
			auto task = std::make_shared<std::packaged_task<return_type()>>(
				std::bind(std::forward<Function>(function), std::forward<Arguments>(arguments)...));
 
			std::future<return_type> res = task->get_future();
			{
				std::unique_lock<std::mutex> lock(m_Mutex);
				//m_WorkQueue.emplace_back([task]() { (*task)(); });
				auto it = quefunpool.CreateSharedObject([task]() { (*task)(); });
				m_WorkQueue.emplace_back(it);
			}
			m_Condition.notify_one();
			return res;
		}
		template <class Function, class... Arguments>
		void AddTask(Function && function, Arguments &&... arguments)
		{
			auto task = quefunpool.CreateSharedObject(std::bind(std::forward<Function>(function), std::forward<Arguments>(arguments)...));
			{
				std::unique_lock<std::mutex> lock(m_Mutex);
				m_WorkQueue.emplace_back(task);
			}
			m_Condition.notify_one();
		}
		//空闲线程数量
		uint32_t ThreadCount() { return m_Threads.size(); }
 
	};
 
}
 
#endif