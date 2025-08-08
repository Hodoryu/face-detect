#ifndef MXDEVICE_HPP
#define MXDEVICE_HPP

namespace mis_device{

class devs
{
private:
    std::map<mcDevice_t,mcCtx_t> m_deviceCtx;
    std::mutex m_mutex;
public:
    devs(){};
    virtual ~devs()
    {
        Clear();
    }
    void Clear()
    {
        for(auto it:m_deviceCtx)
        {
            mcCtxDestroy(it.second);
        }
        m_deviceCtx.clear();
    }
    mcCtx_t GetCtx(mcDevice_t devid)
    {
        std::lock_guard<std::mutex> locker(m_mutex);
        auto it = m_deviceCtx.find(devid);
        if(it!=m_deviceCtx.end())
        {
            return it->second;
        }
        else
        {
            mcDevice_t gdevid;
            mcError_t ret = mcDeviceGet(&gdevid,devid);
            if(ret != mcSuccess)
            {
                printf("mcDeviceGet error %d\n",ret);
                return 0;
            }
            mcCtx_t devctx=0;
            ret= mcCtxCreate(&devctx,0,gdevid);
            if(ret != mcSuccess)
            {
                printf("mcCtxCreate error %d\n",ret);
                return 0;
            }
            m_deviceCtx.emplace(gdevid,devctx);
            return devctx;
        }
    }
};

#if 0
void ClearDevices()
{
    g_n100dev.Clear();
}
#endif
class mxndev
{
public:
    mxndev(mcDevice_t devid)
    {
        static devs  g_n100dev;
        auto devctx = g_n100dev.GetCtx(devid);
        if(devctx)
            mcCtxPushCurrent(devctx);
    }
    virtual ~mxndev()
    {
        mcCtx_t cuctx=0;
        mcCtxPopCurrent(&cuctx);
    }
};


}

#endif