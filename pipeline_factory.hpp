#ifndef __METAX_PIPELINE_FACTORY_HPP
#define __METAX_PIPELINE_FACTORY_HPP
#include "common.hpp"
#include "pipeline.hpp"
class PipelineFactory {
public:
    // 函数指针类型
    using CreateFunc = std::function<std::shared_ptr<Pipeline>()>;

    // 注册函数
    static void Register(const std::string& type, CreateFunc func) {
        auto pipeline_sptr = func();
        getFactory()[type] = pipeline_sptr;
    }

    // 获取对象
    static std::shared_ptr<Pipeline> GetPipeline(const std::string& type) {
        if (getFactory().find(type) != getFactory().end()) {
            return getFactory()[type];
        }
        return std::shared_ptr<Pipeline>(); ; // 如果类型不存在，则返回空指针
    }

    static void UnRegister(){
        for(auto itmap : getFactory()){
            itmap.second->End();
            SMETAX_SAFE_RELEASE_SHAREPOINT(itmap.second);
        }
        getFactory().clear();
    }

private:
    // 使用无序映射存储类型与创建函数的对应关系
    static std::unordered_map<std::string, std::shared_ptr<Pipeline>>& getFactory() {
        static std::unordered_map<std::string, std::shared_ptr<Pipeline> > factory;
        return factory;
    }
};

// 注册不同类型的对象创建函数
void registerObjects() {
    PipelineFactory::Register("human", [](){
        auto pipeline = std::make_shared<HumanScorePipeline>(); 
        pipeline->SetType(PipeTypeEnum::PIPELINE_HUMAN_TYPE);
        pipeline->SetVideoHW(1920, 1080);
        return pipeline; 
    });
    PipelineFactory::Register("car", [](){
        auto pipeline = std::make_shared<CarScorePipeline>(); 
        pipeline->SetType(PipeTypeEnum::PIPELINE_CAR_TYPE);
        pipeline->SetVideoHW(1920, 1080);
        return pipeline; 
    });
    PipelineFactory::Register("face", [](){ 
        auto pipeline = std::make_shared<FaceScorePipeline>(); 
        pipeline->SetType(PipeTypeEnum::PIPELINE_FACE_TYPE);
        pipeline->SetVideoHW(1920, 1080);
        return pipeline; 
    });
    PipelineFactory::Register("bicycle", [](){ 
        auto pipeline = std::make_shared<BicyleScorePipeline>(); 
        pipeline->SetType(PipeTypeEnum::PIPELINE_BICYCLE_TYPE);
        pipeline->SetVideoHW(1920, 1080);
        return pipeline; 
    });
}

#endif//__METAX_PIPELINE_FACTORY_HPP