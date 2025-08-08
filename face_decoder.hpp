#ifndef FACE_DECODERS_HPP
#define FACE_DECODERS_HPP

struct decoderyuv
{
    decoderyuv():packet(nullptr),yuv(nullptr){}
    std::shared_ptr<MXPacket> packet;
    std::shared_ptr<MXImage>  yuv;
    
};
struct Decoders
{
    Decoders(std::shared_ptr<DecoderI> pd):pdecodr(pd)
    {
        //m_frameindex.store(0);
    }
    std::map<uint32_t,decoderyuv> m_sendpackets;
    std::shared_ptr<DecoderI> pdecodr;
    //std::atomic<uint64_t> m_frameindex;
    std::mutex m_mtx;
    void  RecodedSendPacket(uint64_t packeth,std::shared_ptr<MXPacket> packet)
    {
        //uint64_t inthandle = m_frameindex++;
        m_mtx.lock();
        //printf("decoder re  %ld \n",packeth);
        m_sendpackets[packeth].packet=packet;
        m_mtx.unlock();
        //return inthandle;
    }
    void RecoredDecodedYuv(std::shared_ptr<MXImage> yuv)
    {
        //因为解码输出是按顺序来的
        std::unique_lock<std::mutex> locker(m_mtx);
        for(auto &it:m_sendpackets)
        {
            if(!it.second.yuv )
            {
                it.second.yuv = yuv;
                it.second.yuv->i64time = it.first;
                //printf(" %ld jilu yuv\n",it.first);
                break;
            }
        }
    }
    void PopPakcets(uint64_t packeth,decoderyuv &yuv)
    {
        std::unique_lock<std::mutex> locker(m_mtx);
        auto it=m_sendpackets.find(packeth);
        if(it!= m_sendpackets.end())
        {
            yuv = it->second;
            m_sendpackets.erase(it);
        }
    }
    size_t PacketNb()
    {
        std::unique_lock<std::mutex> locker(m_mtx);
        return m_sendpackets.size();
    }
};

#endif