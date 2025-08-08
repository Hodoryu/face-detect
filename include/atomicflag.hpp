#ifndef __METAX_ATOMICFLAG_HPP__
#define __METAX_ATOMICFLAG_HPP__
namespace mis_cpu_engin
{
class atomicflag
{
public:
    bool bFlagIn()
    {
        return !threadflag.test_and_set();
    }
    void ClearFlag()
    {
        threadflag.clear();  
    }
private:
   std::atomic_flag threadflag= ATOMIC_FLAG_INIT;
};
}
#endif