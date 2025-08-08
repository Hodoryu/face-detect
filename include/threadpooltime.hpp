#ifndef THREAD_POOL_TIME_H
#define THREAD_POOL__TIME_H
 
#include <vector>
#include <queue>
#include <list>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>
#include <chrono>
 
namespace mis_cpu_engin
{
	//线程池,可以提交变参函数或拉姆达表达式的匿名函数执行,可以获取执行返回值
	//不支持类成员函数, 支持类静态成员函数或全局函数,Opteron()函数等
	class ThreadPool_Time
	{
		
	private:
		using Task = std::function<void()>;
		std::mutex          m_Mutex;
		/** This is a list of jobs submitted to the thread pool.
		* This is the only place where the jobs are submitted.
		* Filled by AddWork, emptied by ThreadExecute. */
		struct  TimerQunFun
		{
			/* data */
			TimerQunFun(int64_t nettime,std::function<void()> fun):m_fun(fun)
			{
				nextruntime = std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::steady_clock::now());
				nextruntime +=std::chrono::microseconds(nettime);
			}
			//std::chrono::microseconds nexttime;
			std::chrono::time_point<std::chrono::steady_clock, std::chrono::microseconds> nextruntime;
			std::function<void()> m_fun;
		};
		
		//std::deque<std::shared_ptr<TimerQunFun>> m_WorkQueue;
		std::list<std::shared_ptr<TimerQunFun>> m_Worklist;
 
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
			while (!m_Stopping.load())
			{
				auto task = GetNextRunTask();
				if(task)
				{
					std::function<void()> taskfun = std::move(task->m_fun);
					taskfun();
				}
				else
				{
					auto nexttime =GetNextRunDurationMico();
					if(nexttime>0)
					{
						std::unique_lock<std::mutex> mutexHolder(m_Mutex);
						m_Condition.wait_for(mutexHolder,std::chrono::microseconds(nexttime));
					}
					else if(nexttime<0)
					{
						std::unique_lock<std::mutex> mutexHolder(m_Mutex);
						m_Condition.wait(mutexHolder);
					}
					else 
					{
					}
				}
			}
		}
		std::shared_ptr<TimerQunFun> GetNextRunTask()
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			if(m_Worklist.empty()) return std::shared_ptr<TimerQunFun>(nullptr);
			std::chrono::time_point<std::chrono::steady_clock, std::chrono::microseconds> timenow=std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::steady_clock::now());
			auto p = m_Worklist.front();//std::move(m_WorkQueue.front());
			if(timenow >= p->nextruntime)
        	{
				m_Worklist.pop_front();
				return p;	
			}
			return std::shared_ptr<TimerQunFun>(nullptr);
		}
		int64_t GetNextRunDurationMico()
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			if(m_Worklist.empty()) return -1;
			std::chrono::duration<double, std::micro> tm = m_Worklist.front()->nextruntime - std::chrono::steady_clock::now();
			
			return tm.count();
		}
	public:
		ThreadPool_Time(){};
		ThreadPool_Time(int thnb)
		{
			for (int i = 0; i < thnb; ++i)
			{
				m_Threads.emplace_back(std::thread(&ThreadPool_Time::ThreadExecute,this));
			}
		}
		virtual ~ThreadPool_Time()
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
				m_Threads.emplace_back(std::thread(&ThreadPool_Time::ThreadExecute,this));
			}
		}
		int GetNumberOfCurrentlyIdleThreads()
		{
			std::unique_lock<std::mutex> mutexHolder(m_Mutex);
			return int(m_Threads.size()) - int(m_Worklist.size());
		}
		// 提交一个任务
		// 调用.get()获取返回值会等待任务执行完,获取返回值
		template <class Function, class... Arguments>
		auto AddWork(int64_t nexttime,Function && function, Arguments &&... arguments)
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
				auto ittask = std::make_shared<TimerQunFun>(nexttime,[task]() { (*task)(); });
				auto it = m_Worklist.begin();
				bool binsert =false;
				while(it != m_Worklist.end())
				{
					if((*it)->nextruntime>ittask->nextruntime)
					{
						m_Worklist.insert(it,ittask);
						binsert =true;
						break;    
					}
					++it;
				}
				if(!binsert)
					m_Worklist.emplace_back(ittask);
			}
			m_Condition.notify_one();
			return res;
		}

		template <class Function, class... Arguments>
		void AddTimeWork(int64_t nexttime,Function && function, Arguments &&... arguments)
		{
			{
				std::unique_lock<std::mutex> lock(m_Mutex);
				auto ittask  = std::make_shared<TimerQunFun>(nexttime,std::bind(std::forward<Function>(function), std::forward<Arguments>(arguments)...));
				auto it      = m_Worklist.begin();
				bool binsert = false;
				while(it != m_Worklist.end())
				{
					if((*it)->nextruntime>ittask->nextruntime)
					{
						m_Worklist.insert(it,ittask);
						binsert =true;
						break;    
					}
					++it;
				}
				if(!binsert)
					m_Worklist.emplace_back(ittask);
			}
			m_Condition.notify_one();
		}
		//空闲线程数量
		uint32_t ThreadCount() { return m_Threads.size(); }
 
	};
 
}
 
#endif