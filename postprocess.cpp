
#include <stdio.h>
#include <stdlib.h>
#define __STDC_FORMAT_MACROS
#include <inttypes.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <math.h>
#include <functional>
#include <iostream>
#include <fstream>
#include "Inferencei.hpp"
#include "postprocess.hpp"


template<typename T>
 T Clip(T ori,T min,T max)
 {
    ori = ori<min?min:ori;
    ori = ori>max?max:ori;
    return ori;
 }
void mx_nms(std::vector<BaseObjectN>& input, std::vector<BaseObjectN>& output, float nms_threshold, float width, float height)
{
    // 按box分值从大到小排序
    std::sort(input.begin(), input.end(),
        [](const BaseObjectN& a, const BaseObjectN& b)
    {
        return a.score > b.score;
    });

    int box_num = input.size();
    // 记录box是否被过滤
    std::vector<int> merged(box_num, 0);

    for (int i = 0; i < box_num; i++)
    {
        if (merged[i])
            continue;

        output.push_back(input[i]);

        float h0 = input[i].box.h * height;
        float w0 = input[i].box.w * width;

        float area0 = h0 * w0;

        for (int j = i + 1; j < box_num; j++)
        {
            if (merged[j])
                continue;

            float inner_x0 = std::max(input[i].box.x *width ,input[j].box.x*width) ;//std::max(input[i].x1, input[j].x1);
            float inner_y0 = std::max(input[i].box.y *height,input[j].box.y*height);//input[i].box.pt.y > input[j].box.pt.y ? input[i].box.pt.y : input[j].box.pt.y;

            float inner_x1 = std::min((input[i].box.x +input[i].box.w)*width ,(input[j].box.x+input[j].box.w)*width);//input[i].box.pb.x < input[j].box.pb.x ? input[i].box.pb.x : input[j].box.pb.x;  //
            float inner_y1 = std::min((input[i].box.y +input[i].box.h)*height,(input[j].box.y+input[j].box.h)*height);//input[i].box.pb.y < input[j].box.pb.y ? input[i].box.pb.y : input[j].box.pb.y;

            float inner_h = inner_y1 - inner_y0 + 1;
            float inner_w = inner_x1 - inner_x0 + 1;

            if (inner_h <= 0.0 || inner_w <= 0.0)
                continue;

            float inner_area = inner_h * inner_w;
            
            float h1 = input[j].box.h *height;
            float w1 = input[j].box.w *width;

            float area1 = h1 * w1;

            float iou = inner_area / (area0 + area1 - inner_area);
            if (iou > nms_threshold)
                merged[j] = 1;
        }
    }
}


struct imagesize
{
    imagesize(int h,int w):height(h),width(w){}
    int height;
    int width;
};


class retinaface_pp:public postprocess
{
public:
    virtual void init()
    {
        std::vector<imagesize> fearuremaps;
        for(auto it:steps)
        {
            fearuremaps.push_back(imagesize((int)std::ceil((float)inputheight/it),(int)std::ceil((float)inputwdth/it)));
        }
        int findex =0;
        for(;findex< fearuremaps.size();findex++)
        {
            auto  min_sizes = minimgzie[findex];
            for(int i=0;i<fearuremaps[findex].height;i++)
            {
                for(int j=0;j<fearuremaps[findex].width;j++)
                {
                    for(int mini=0;mini<min_sizes.size();mini++)
                    {
                        auto s_kx = min_sizes[mini] /(float)inputwdth;
                        auto s_ky = min_sizes[mini] / (float)inputheight;
                        float jx = j+0.5;
                        auto dense_cx = jx*steps[findex]/(float)inputwdth;//    [x * steps[k] / image_size[1] for x in [j + 0.5]]
                        float iy = i+0.5;
                        auto dense_cy = iy* steps[findex] /(float)inputheight; //for y in [i + 0.5]]
                        m_anchprs.emplace_back(dense_cx);
                        m_anchprs.emplace_back(dense_cy);
                        m_anchprs.emplace_back(s_kx);
                        m_anchprs.emplace_back(s_ky);
                        //LogOut("Common", L_DEBUG, "anchors %d value %f,%f,%f,%f",anchors.size()/4,dense_cx,dense_cy,s_kx,s_ky);
                    }
                }
            }
        }
    }
    void Decode(float *outputdata,float *outdata1,std::vector<float>anchors,std::vector<float> scores,float minscore,int width,int height,std::vector<BaseObjectN>&boxs)
    {
        float variances[2]={0.1,0.2};
        float x = 0,y=0,w,h;
        float x1 = 0,y1=0,x2,y2;
        int  boxsize=0;
        int  lminde=0;
        for(int i=0;i<anchors.size();i+=4)
        {
            if(scores[boxsize]<minscore)
            {
                boxsize++;
                lminde +=10;
                continue;
            } 
            //x,y 是中心点    
            x = anchors[i]   + outputdata[i] *variances[0] *anchors[i+2];
            y = anchors[i+1] + outputdata[i+1] *variances[0] *anchors[i+3];
            w = anchors[i+2] * std::exp(outputdata[i+2] * variances[1]);
            h = anchors[i+3] * std::exp(outputdata[i+3] * variances[1]);

            x1 = x- w/2;
            y1 = y- h/2;

            //w += x1;
            //h += y1;


            BaseObjectN box;
            box.box.x = Clip<float>(x1,0,1.0);
            box.box.y = Clip<float>(y1,0,1.0);
            box.box.w = Clip<float>(w,0,1.0);
            box.box.h = Clip<float>(h,0,1.0);
            //LogOut("Common", L_DEBUG, "boxs %d value %f,%f,%f,%f",i/4,x,y,w,h);

            //LogOut("Common", L_DEBUG, "boxs %d value %d,%d,%d,%d",i/4,x,y,w,h);
            box.score =scores[boxsize] ; 
            box.lableid =0;
            
            Pp_MXPoint<float> lmask;
            lmask.x= anchors[i] + outdata1[lminde] * variances[0] * anchors[i+2];
            lmask.y= anchors[i+1] + outdata1[lminde+1] * variances[0] * anchors[i+3];
            box.m_point.emplace_back(lmask);

            lmask.x = anchors[i] + outdata1[lminde+2] * variances[0] * anchors[i+2];
            lmask.y = anchors[i+1] + outdata1[lminde+3] * variances[0] * anchors[i+3];
            box.m_point.emplace_back(lmask);

            lmask.x = anchors[i] + outdata1[lminde+4] * variances[0] * anchors[i+2];
            lmask.y = anchors[i+1] + outdata1[lminde+5] * variances[0] * anchors[i+3];
            box.m_point.emplace_back(lmask);

            lmask.x = anchors[i] + outdata1[lminde+6] * variances[0] * anchors[i+2];
            lmask.y = anchors[i+1] + outdata1[lminde+7] * variances[0] * anchors[i+3];
            box.m_point.emplace_back(lmask);

            lmask.x = anchors[i] + outdata1[lminde+8] * variances[0] * anchors[i+2];
            lmask.y = anchors[i+1] + outdata1[lminde+9] * variances[0] * anchors[i+3];
            box.m_point.emplace_back(lmask);
            boxs.emplace_back(box);
            boxsize++; 
            lminde +=10;
        }
    

    }
    virtual void DoDetection(std::vector<std::shared_ptr<msi_dla_engin::OutPutTensorData>> & outputdata,std::vector<BaseObjectN> &output,int oriwidth,int oriheight, float& score)
    {
        float *boxdata = (float *)outputdata[0]->Data();
        float *scoredata =  (float *)outputdata[1]->Data();
        float *landmdata = (float *)outputdata[2]->Data();

        size_t scoredatalen = outputdata[1]->Size();
        std::vector<float> scores;
        for(int i=0;i<scoredatalen;i+=2)
        {
            scores.push_back(scoredata[i+1]);
        }
        std::vector<BaseObjectN> nmsoutput;
        Decode(boxdata,landmdata,m_anchprs,scores,threshold,inputwdth,inputheight,nmsoutput);
        if(nmsoutput.size()>0)
        {
            //mx_nms(nmsoutput,output,0.45,(float)inputwdth,(float)inputheight);
             std::sort(nmsoutput.begin(), nmsoutput.end(),
                [](const BaseObjectN& a, const BaseObjectN& b)
            {
                return a.score > b.score;
            });
            score = nmsoutput[0].score;
            output.emplace_back(nmsoutput.front());

            float xradio = (float)inputwdth/(float)oriwidth;
            float yradio = (float)inputheight/(float)oriheight;

            if(yradio>xradio){
                //float minradio= (float)oriheight/xminradio /(float)inputheight;

                for(auto &it:output)
                {
                    it.box.y *=inputheight;// minradio * oriheight;
                    it.box.y  /= xradio;
                    it.box.h *=inputheight;
                    it.box.h /= xradio;
                    it.box.x *= inputwdth;
                    it.box.x /= xradio;
                    it.box.w *= inputwdth;
                    it.box.w /= xradio;
                    for(auto &ipo:it.m_point)
                    {
                        ipo.x *= inputwdth;
                        ipo.y *= inputheight;
                        ipo.x /= xradio;
                        ipo.y /= xradio;
                    }
                    float w_exp = 0.25,h_exp_top = 0.3,h_exp_bottom = 0.1;
                    auto xmin_exp = int(std::max((float)0.0, it.box.x -it.box.w*w_exp));
                    auto ymin_exp = int(std::max((float)0, it.box.y-it.box.h*h_exp_top));
                    auto xmax_exp = int(std::min((float)oriwidth, (it.box.x +it.box.w)+it.box.w*w_exp));
                    auto ymax_exp = int(std::min((float)oriheight, (it.box.y +it.box.h)+it.box.h*h_exp_bottom));
                    it.box.x = xmin_exp ;
                    it.box.w = xmax_exp - xmin_exp;
                    it.box.y = ymin_exp;
                    it.box.h = ymax_exp-ymin_exp;
                    for(auto &ipo:it.m_point)
                    {
                        ipo.x -=xmin_exp;
                        ipo.y -= ymin_exp;
                    }
                }

            }else {
                for(auto &it:output)
                {
                    it.box.y *=inputheight;// minradio * oriheight;
                    it.box.y  /= yradio;
                    it.box.h *=inputheight;
                    it.box.h /= yradio;
                    it.box.x *= inputwdth;
                    it.box.x /= yradio;
                    it.box.w *= inputwdth;
                    it.box.w /= yradio;
                    for(auto &ipo:it.m_point)
                    {
                        ipo.x *= inputwdth;
                        ipo.y *= inputheight;
                        ipo.x /= yradio;
                        ipo.y /= yradio;
                    }

                    float w_exp = 0.25,h_exp_top = 0.3,h_exp_bottom = 0.1;
                    auto xmin_exp = int(std::max((float)0.0, it.box.x -it.box.w*w_exp));
                    auto ymin_exp = int(std::max((float)0, it.box.y-it.box.h*h_exp_top));
                    auto xmax_exp = int(std::min((float)oriwidth, (it.box.x +it.box.w)+it.box.w*w_exp));
                    auto ymax_exp = int(std::min((float)oriheight, (it.box.y +it.box.h)+it.box.h*h_exp_bottom));
                    it.box.x = xmin_exp ;
                    it.box.w = xmax_exp - xmin_exp;
                    it.box.y = ymin_exp;
                    it.box.h = ymax_exp-ymin_exp;
                    for(auto &ipo:it.m_point)
                    {
                        ipo.x -=xmin_exp;
                        ipo.y -= ymin_exp;
                    }
                }
                
                
            }
            //人脸区域 再扩展下
        }
    }
    std::vector<float> m_anchprs;
    
    std::vector<float> steps={8,16,32};
    std::vector<std::vector<float>> minimgzie ={{16,32},{64,128},{256,512}};
};


postprocess *CreatePostProcess(std::string ppname)
{
    if(ppname.compare("retinaface")==0)
    {
        return new retinaface_pp();
    }
}
