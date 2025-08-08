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
#include "math.h"
#include "metax_json_parse.hh"
#include "sstream"

namespace maca
{
int32_t JsonParser::WriteJsonToFile(json11::Json my_json, std::string file_name)
{
    //write json body into a file
    if (my_json.is_null()) {
       // #LogOut("Common", L_ERROR, "WriteJsonToFile config failed with empty my_json!");
        return -10;
    }
    if (file_name.empty()) {
        //#LogOut("Common", L_ERROR, "Parse config failed with empty file_name!");
        return -9;
    }

    std::ofstream fout(file_name, std::ios::out | std::ios::trunc);
    //if(true == fout.is_open())
   // MISC_CHK_CONDITION_REPORT(true == fout.is_open(), METAX_ERRCODE_COMMON_OPEN_FILES_ERROR, "%s open fail, can't save push info\n", file_name.c_str());

    fout << my_json.dump();
    fout.close();
    return 0;
}

int32_t JsonParser::ParseJsonFromFile(json11::Json &my_json, std::string file_name)
{
    //parse json body from a file
    if (file_name.empty()) {
        //LogOut("Common", L_ERROR, "Parse config failed with empty file_name!");
        return -8;
    }
    std::string err;
    std::fstream fin(file_name, std::ios_base::in);
    std::stringstream buf;
    buf << fin.rdbuf();
    fin.close();

    my_json = json11::Json::parse(buf.str(), err);
    if (!err.empty()) {
        //LogOut("Common", L_ERROR, "Parse config[%s] failed with error [%s]!", file_name.c_str(), err.c_str());
        return -7;
    }

    return 0;
}

int32_t JsonParser::ParseJsonFromString(json11::Json &my_json, std::string json_string)
{
    //parse json body from json string
    if (json_string.empty()) {
        //LogOut("Common", L_ERROR,"Parse json_string failed with empty string!\n");
        return -6;
    }

    std::string err;
    my_json = json11::Json::parse(json_string, err);
    if (!err.empty()) {
        //LogOut("Common", L_ERROR, "Parse my_json[%s] failed with error [%s]!", my_json.dump().c_str(), err.c_str());
        //return ST_ERRCODE_JSON_FORMAT;
    }

    return 0;
}

int32_t JsonParser::ParsePath(const json11::Json &my_json, std::string &key_path, json11::Json &json_info, std::string &key)
{
    //parse key from a string like 'abc#bcd#cde'
    int pos_first = 0;
    int pos_end = 0;
    if (!my_json.is_object()) {
        //LogOut("Common", L_ERROR,"GetArray failed with my_json is not object!");
        return -2;
    }
    if (key_path.empty()) {
        //LogOut("Common", L_ERROR,"GetArray failed with empty key_path!");
        return -1;
    }
    json_info = my_json;
    for (char key_flg : key_path) {
        if ('#' == key_flg && json_info.is_object()) {
            key = key_path.substr(pos_first, pos_end - pos_first);
            pos_first = pos_end + 1;
            if (json_info[key].is_null()) {
                //LogOut("Common", L_ERROR,"GetArray failed with json_info[%s] is null!", key.c_str());
                return -3;
            } else if (!json_info[key].is_object()) {
                //LogOut("Common", L_ERROR,"GetArray failed with json_info[%s] is not a object!", key.c_str());
                return -4;
            } else {
                json_info = json_info[key];
            }
        }
        pos_end++;
    }
    key = key_path.substr(pos_first);
    return 0;
}
}  // namespace stardust
