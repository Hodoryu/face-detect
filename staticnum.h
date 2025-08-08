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
#ifndef STATICNUM_H_
#define STATICNUM_H_
//#include "applog.hh"
class st_numb
{
public:
	st_numb(){
		//m_nb=0;
		nstarttime =std::chrono::steady_clock::now();
	};
	int64_t presecondnb(){
		if(state.load()==0)
		{
			std::chrono::duration<double, std::milli> tm = std::chrono::steady_clock::now() - nstarttime;
			if(tm.count()>0)
			{
				double timeintervl =  tm.count();
				double snb =m_nb.load();
				return (int64_t)std::round(snb*1000/timeintervl);
			}
			else
			{
				return 0;
			}
		}
		else
		{
			std::chrono::duration<double, std::milli> tm = stoptime - nstarttime;
			if(tm.count()>0)
			{
				double timeintervl =  tm.count();
				double snb =m_nb.load();
				return (int64_t)std::round(snb*1000/timeintervl);
			}
			else
			{
				return 0;
			}
		}
	};
	void  nbinc()
	{
		if(m_nb.load()==0)
		{
			nstarttime =std::chrono::steady_clock::now();
		}
		m_nb++;
	}
	int64_t nb(){
		return m_nb.load();
	}
	void reset()
	{
		nstarttime = std::chrono::steady_clock::now();
		m_nb.store(0);
	}
	int64_t SampledTime()
	{
		std::chrono::duration<double, std::milli> tm = std::chrono::steady_clock::now() - nstarttime;
		return tm.count();
	}
	void StopStatic()
	{
		state.store(1);
		stoptime = std::chrono::steady_clock::now();
	}
protected:
	std::atomic<int64_t> m_nb=0;	
	std::chrono::steady_clock::time_point nstarttime;
	std::atomic<int> state=0;
	std::chrono::steady_clock::time_point stoptime;
};

class st_bps
{
public:
	st_bps()
	{
		st_p =0;
		nstarttime =std::chrono::steady_clock::now();
	}
	int64_t preseconst(){
		std::chrono::duration<double, std::milli> tm = std::chrono::steady_clock::now() - nstarttime;
		if(tm.count()>0)
		{
			return st_p*1000/tm.count();
		}
		else
		{
			return 0;
		}
	};
	void AddSt(int64_t inst)
	{
		std::chrono::duration<double, std::milli> tm = std::chrono::steady_clock::now() - nstarttime;
		if(tm.count()>=60*60*1000ul) //一个小时重新统计
		{
			nstarttime = std::chrono::steady_clock::now();
			st_p =0;
		}
		st_p += inst;
	}
protected:
	int64_t st_p;
	std::chrono::steady_clock::time_point nstarttime;
};

#endif
