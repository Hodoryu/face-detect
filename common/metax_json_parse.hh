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
#ifndef __METAX_JSON_PARSE_HH__
#define __METAX_JSON_PARSE_HH__
#include <functional>
#include <iostream>
#include <fstream>
#include "json11.hpp"

namespace maca
{
class JsonParser
{
    private:
    /* data */
    public:
    JsonParser(){};
    ~JsonParser(){};
    /**
     * @description: write json body into a file
     * @param {in} my_json, the json body you want to write to file
     * @param {in} file_name, the file path that you want to write to
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t WriteJsonToFile(json11::Json my_json, std::string file_name);

    /**
     * @description: parse json body from a file
     * @param {in} file_name, path of the file that you want to parse
     * @param {out} my_json, json body get from the file you put in
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t ParseJsonFromFile(json11::Json &my_json, std::string file_name);

    /**
     * @description: parse json body from string
     * @param {in} json_string, string that you want to parse
     * @param {out} my_json, json body get from the file you put in
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t ParseJsonFromString(json11::Json &my_json, std::string json_string);

    /**
     * @description: parse key from a string like 'abc#bcd#cde'
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} the last json object like "cde":"value"
     * @param {out} the lase key in the key_path like "cde"
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t ParsePath(const json11::Json &my_json, std::string &key_path, json11::Json &json_info, std::string &key);

    /**
     * @description: parse a array item form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} array item get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetArray(const json11::Json &my_json, std::string key_path, json11::Json::array &json_array);

    /**
     * @description: parse a object item form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} object item get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetObject(const json11::Json &my_json, std::string key_path, json11::Json::object &json_object);

    /**
     * @description: parse a bool value form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} bool value get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetBool(const json11::Json &my_json, std::string key_path, bool *value);

    /**
     * @description: parse a float value form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} float value get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetFloat(const json11::Json &my_json, std::string key_path, float *value);

    /**
     * @description: parse a int value form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} int value get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetInt(const json11::Json &my_json, std::string key_path, int *value);

    /**
     * @description: parse a string value form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} string value get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetString(const json11::Json &my_json, std::string key_path, std::string &value);

    /**
     * @description: parse a int list form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} int_list get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetIntList(const json11::Json &my_json, std::string key_path, std::function<void(int)> intFunc);

    /**
     * @description: parse a string list form a json body
     * @param {in} my_json, the json body that you want to parse from
     * @param {in} key_path, the key path that you want to parse from your json ,like 'abc#bcd#cde'
     * @param {out} string list get from my_json
     * @return return 0 while success, error code please see in stardust_errno.hpp
     */
    static int32_t GetStringList(const json11::Json &my_json, std::string key_path, std::function<void(std::string)> strFunc);

    /**
     * @name: CmpArray
     * @brief: Compare whether the array elements of key_path of json1 and json2 are consistent,
     *         and need to sort according to sort flag before compare
     * @param {const json11::Json &json1}
     * @param {const json11::Json &json2}
     * @param {std::string key_path}
     * @param {bool sort}
     * @return {st_errcode_e}
     */
    static int CmpArray(const json11::Json &json1, const json11::Json &json2, std::string key_path, bool sort);
};

}  // namespace maca

#endif  //__METAX_JSON_PARSE_H__
