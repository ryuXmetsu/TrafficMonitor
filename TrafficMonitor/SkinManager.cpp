#include "stdafx.h"
#include "SkinManager.h"
#include "Common.h"
#include "TrafficMonitor.h"
#include "SettingsHelper.h"

CSkinManager CSkinManager::m_instance;

const std::wstring SKIN_SETTINGS_PREFIX = L"skin_";

void CSkinManager::Init()
{
    if (!m_init)    //防止重复加载
    {
        //获取所有皮肤名称
        CCommon::GetFiles((theApp.m_skin_path + L"*").c_str(), [&](const wstring& file_name)
            {
                if (CCommon::IsFolder(theApp.m_skin_path + file_name))
                    m_skins.push_back(file_name);
            });
        if (m_skins.empty())
            m_skins.push_back(L"");

        //载入所有皮肤的独立设置
        CSettingsHelper ini;
        std::vector<std::wstring> skin_data_app_names = ini.GetAllAppName(SKIN_SETTINGS_PREFIX);
        for (const std::wstring& skin_name : skin_data_app_names)
        {
            const std::wstring resolved_name = MigrateBundledSkinName(skin_name);
            if (resolved_name != skin_name &&
                std::find(skin_data_app_names.begin(), skin_data_app_names.end(), resolved_name) != skin_data_app_names.end())
                continue;
            std::wstring app_name = SKIN_SETTINGS_PREFIX + skin_name;
            //判断皮肤是否存在
            if (std::find(m_skins.begin(), m_skins.end(), resolved_name) != m_skins.end())
            {
                CSkinFile skin_file;
                if (!skin_file.Load(resolved_name))
                    continue;
                //获取皮肤所有显示项目
                std::set<CommonDisplayItem> skin_all_items;
                skin_file.GetSkinDisplayItems(skin_all_items);

                SkinSettingData data;
                //文本颜色
                ini.LoadMainWndColors(app_name.c_str(), L"text_color", skin_all_items, data.text_colors, 16384); //根据皮肤是否存在来设置默认的文本颜色，皮肤文件不存在时文本颜色默认为白色
                data.specify_each_item_color = ini.GetBool(app_name.c_str(), L"specify_each_item_color", false);
                //字体
                FontInfo default_font{};
                default_font.name = theApp.m_str_table.GetLanguageInfo().default_font_name.c_str();
                default_font.size = 10;
                ini.LoadFontData(app_name.c_str(), data.font, default_font);
                //显示文本
                ini.LoadDisplayStr(app_name.c_str(), data.disp_str, true);
                ini.LoadPluginDisplayStr(app_name.c_str(), data.disp_str, true);

                m_skin_setting_data_map[resolved_name] = data;
            }
        }
        m_init = true;
    }
}

CSkinManager& CSkinManager::Instance()
{
    return m_instance;
}

std::wstring CSkinManager::GetSkinName(int index) const
{
    if (index >= 0 && index < static_cast<int>(m_skins.size()))
        return m_skins[index];
    else
        return std::wstring();
}

int CSkinManager::FindSkinIndex(const std::wstring& skin_name) const
{
    std::wstring _skin_name{ skin_name };
    SkinNameNormalize(_skin_name);
    for (size_t i{}; i < m_skins.size(); i++)
    {
        if (m_skins[i] == _skin_name)
            return static_cast<int>(i);
    }
    return 0;
}

bool CSkinManager::GetSkinSettingDataByIndex(int index, SkinSettingData& skin_data)
{
    std::wstring skin_name = GetSkinName(index);
    if (!skin_name.empty())
    {
        auto iter = m_skin_setting_data_map.find(skin_name);
        if (iter != m_skin_setting_data_map.end())
        {
            skin_data = iter->second;
            return true;
        }
    }
    return false;
}

const vector<wstring>& CSkinManager::GetSkinNames() const
{
    return m_skins;
}

int CSkinManager::Size() const
{
    return static_cast<int>(m_skins.size());
}

void CSkinManager::AddSkinSettingData(const std::wstring& skin_name, const SkinSettingData& data)
{
    m_skin_setting_data_map[skin_name] = data;
}

void CSkinManager::Save()
{
    //保存所有皮肤的独立配置
    CSettingsHelper ini;
    for (const auto& data : m_skin_setting_data_map)
    {
        std::wstring app_name = SKIN_SETTINGS_PREFIX + data.first;
        //文本颜色
        ini.SaveMainWndColors(app_name.c_str(), L"text_color", data.second.text_colors);
        ini.WriteBool(app_name.c_str(), L"specify_each_item_color", data.second.specify_each_item_color);
        //字体
        ini.SaveFontData(app_name.c_str(), data.second.font);
        //显示文本
        ini.SaveDisplayStr(app_name.c_str(), data.second.disp_str);
        ini.SavePluginDisplayStr(app_name.c_str(), data.second.disp_str);
    }

    //移除不存在的皮肤配置
    //获取所有皮肤配置段
    auto all_skin_section = ini.GetAllAppName(SKIN_SETTINGS_PREFIX);
    for (const auto& skin_name : all_skin_section)
    {
        //判断皮肤配置是否存在
        auto iter = m_skin_setting_data_map.find(skin_name);
        //如果皮肤配置不存在，则将它从ini文件中移除
        if (iter == m_skin_setting_data_map.end())
        {
            ini.RemoveSection(SKIN_SETTINGS_PREFIX + skin_name);
        }
    }

    ini.Save();
}

void CSkinManager::SkinSettingDataFronSkin(SkinSettingData& skin_setting_data, const CSkinFile& skin_file)
{
    //获取皮肤所有显示项目
    std::set<CommonDisplayItem> skin_all_items;
    skin_file.GetSkinDisplayItems(skin_all_items);
    //获取皮肤的文字颜色
    skin_setting_data.specify_each_item_color = skin_file.GetSkinInfo().specify_each_item_color;
    int i{};

    for (const auto& item : skin_all_items)
    {
        skin_setting_data.text_colors[item] = skin_file.GetSkinInfo().TextColor(i);
        i++;
    }
    //获取皮肤的字体
    if (!skin_file.GetSkinInfo().font_info.name.IsEmpty())
    {
        skin_setting_data.font = skin_file.GetSkinInfo().font_info;
    }
    else
    {
        skin_setting_data.font.name = theApp.m_str_table.GetLanguageInfo().default_font_name.c_str();
        skin_setting_data.font.size = 10;
    }
    if (skin_file.GetSkinInfo().font_info.size >= MIN_FONT_SIZE && skin_file.GetSkinInfo().font_info.size <= MAX_FONT_SIZE)
        skin_setting_data.font.size = skin_file.GetSkinInfo().font_info.size;

    //获取项目的显示文本
    if (!skin_file.GetLayoutInfo().no_label)
    {
        if (!skin_file.GetSkinInfo().display_text.IsInvalid())
        {
            for (const auto& display_item : skin_all_items)
                skin_setting_data.disp_str.Get(display_item) = skin_file.GetSkinInfo().display_text.GetConst(display_item);
        }
        //获取皮肤默认的显示文本
        else
        {
            //获取所有显示项目的默认显示文本
            for (const auto& display_item : skin_all_items)
                skin_setting_data.disp_str.Get(display_item) = display_item.DefaultString(true);
        }
    }
}

void CSkinManager::SkinNameNormalize(std::wstring& skin_name)
{
    //如果名称前面有斜杠，则将它去掉
    if (!skin_name.empty() && (skin_name[0] == L'\\' || skin_name[0] == L'/'))
    {
        skin_name = skin_name.substr(1);
    }

}

std::wstring CSkinManager::MigrateBundledSkinName(const std::wstring& skin_name)
{
    static const std::map<std::wstring, std::wstring> renamed = {
        { L"0默认皮肤", L"zhongyang_01" },
        { L"皮肤01", L"zhongyang_02" },
        { L"皮肤02", L"zhongyang_03" },
        { L"皮肤03", L"zhongyang_04" },
        { L"皮肤04", L"zhongyang_05" },
        { L"皮肤05", L"zhongyang_06" },
        { L"皮肤06", L"zhongyang_07" },
        { L"皮肤07", L"zhongyang_08" },
        { L"皮肤08", L"zhongyang_09" },
        { L"皮肤09", L"zhongyang_10" },
        { L"皮肤10", L"zhongyang_11" },
        { L"皮肤11", L"zhongyang_12" },
        { L"皮肤10（竖排）", L"zhongyang_13" },
        { L"默认皮肤2", L"zhongyang_14" },
        { L"xml_test", L"zhongyang_15" },
        { L"orbit-slate", L"ryuX_01" },
        { L"orbit-midnight", L"ryuX_02" },
        { L"block-black", L"ryuX_03" },
        { L"block-night", L"ryuX_04" },
        { L"block-day", L"ryuX_05" },
        { L"circuit-night", L"ryuX_06" },
        { L"circuit-day", L"ryuX_07" },
        { L"signal", L"ryuX_08" },
        { L"prism-night", L"ryuX_09" },
        { L"prism-day", L"ryuX_10" },
        { L"halo-night", L"ryuX_11" },
        { L"halo-day", L"ryuX_12" },
        { L"spring", L"ryuX_13" },
        { L"firefly", L"ryuX_14" },
        { L"ember", L"ryuX_15" },
        { L"aero", L"ryuX_16" },
        { L"minimal", L"ryuX_17" },
        { L"vertical", L"ryuX_18" },
        { L"vector", L"ryuX_19" },
        { L"vector-alt", L"ryuX_20" },
        { L"summit", L"ryuX_21" },
        { L"summit-contrast", L"ryuX_22" },
        { L"essential", L"ryuX_23" }
    };
    const auto it = renamed.find(skin_name);
    if (it == renamed.end())
        return skin_name;

    // Keep a user's existing skin folder when it is still present.
    if (CCommon::IsFolder(theApp.m_skin_path + skin_name) ||
        !CCommon::IsFolder(theApp.m_skin_path + it->second))
        return skin_name;
    return it->second;
}
