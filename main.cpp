/*
 * Copyright (c) 2026 HoYoShade-Dev
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64
#include <imgui.h>
#include <reshade.hpp>

#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

extern "C" __declspec(dllexport) const char *NAME = "HoYoShade Copyrights";
extern "C" __declspec(dllexport) const char *DESCRIPTION = "Displays HoYoShade copyright and project information in the ReShade About tab.";
extern "C" __declspec(dllexport) const char *AUTHOR = "HoYoShade-Dev";
extern "C" __declspec(dllexport) const char *WEBSITE = "https://hoyosha.de/";
extern "C" __declspec(dllexport) const char *ISSUES = "https://github.com/DuolaD/HoYoShade/issues";

namespace
{
	enum class ui_language
	{
		english,
		simplified_chinese,
		traditional_chinese
	};

	struct localized_strings
	{
		const char *header;
		const char *subtitle;
		const char *copyright;
		const char *description;
		const char *website_label;
		const char *repo_label;
	};

	std::string query_active_language(reshade::api::effect_runtime *runtime)
	{
		// ReShade sets the thread preferred UI language to the active overlay language
		// (either the user-selected language or the OS default) before invoking reshade_overlay.
		ULONG num = 0, size = 0;
		if (GetThreadPreferredUILanguages(MUI_LANGUAGE_NAME | MUI_UI_FALLBACK, &num, nullptr, &size) && size > 0)
		{
			std::vector<WCHAR> buffer(size);
			if (GetThreadPreferredUILanguages(MUI_LANGUAGE_NAME | MUI_UI_FALLBACK, &num, buffer.data(), &size) && num > 0)
			{
				const int first_len = static_cast<int>(wcslen(buffer.data()));
				if (first_len > 0)
				{
					const int utf8_len = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), first_len, nullptr, 0, nullptr, nullptr);
					if (utf8_len > 0)
					{
						std::string language(static_cast<size_t>(utf8_len), '\0');
						WideCharToMultiByte(CP_UTF8, 0, buffer.data(), first_len, language.data(), utf8_len, nullptr, nullptr);
						return language;
					}
				}
			}
		}

		if (runtime != nullptr)
		{
			char config_lang[64] = {};
			size_t config_size = sizeof(config_lang);
			if (reshade::get_config_value(runtime, "OVERLAY", "Language", config_lang, &config_size) && config_lang[0] != '\0')
				return std::string(config_lang);
		}

		return {};
	}

	ui_language resolve_ui_language(reshade::api::effect_runtime *runtime)
	{
		std::string lang = query_active_language(runtime);
		std::transform(lang.begin(), lang.end(), lang.begin(),
			[](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

		if (lang.compare(0, 2, "zh") == 0)
		{
			if (lang.find("tw") != std::string::npos ||
				lang.find("hk") != std::string::npos ||
				lang.find("mo") != std::string::npos ||
				lang.find("hant") != std::string::npos)
			{
				return ui_language::traditional_chinese;
			}

			return ui_language::simplified_chinese;
		}

		return ui_language::english;
	}

	const localized_strings &get_localized_strings(ui_language lang)
	{
		static constexpr localized_strings zh_cn = {
			"HoYoShade",
			"HoYoShade 适配框架",
			"Copyright (c) 2026 HoYoShade-Dev. 保留所有权利。",
			"基于官方 ReShade 构建的 miHoYo/HoYoverse 游戏适配框架。",
			"官方网站：",
			"开源仓库："
		};

		static constexpr localized_strings zh_tw = {
			"HoYoShade",
			"HoYoShade 適配框架",
			"Copyright (c) 2026 HoYoShade-Dev. 保留所有權利。",
			"基於官方 ReShade 建置的 miHoYo/HoYoverse 遊戲適配框架。",
			"官方網站：",
			"開源倉庫："
		};

		static constexpr localized_strings en_us = {
			"HoYoShade",
			"HoYoShade Adaptation Framework",
			"Copyright (c) 2026 HoYoShade-Dev. All rights reserved.",
			"A third-party miHoYo/HoYoverse game adaptation framework built on official ReShade.",
			"Website: ",
			"Repository: "
		};

		switch (lang)
		{
		case ui_language::simplified_chinese:
			return zh_cn;
		case ui_language::traditional_chinese:
			return zh_tw;
		case ui_language::english:
		default:
			return en_us;
		}
	}

	void draw_about_overlay(reshade::api::effect_runtime *runtime)
	{
		const localized_strings &text = get_localized_strings(resolve_ui_language(runtime));

		ImGui::PushTextWrapPos();

		if (ImGui::CollapsingHeader(text.header, ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::TextUnformatted(text.subtitle);
			ImGui::TextUnformatted(text.copyright);
			ImGui::Spacing();
			ImGui::TextUnformatted(text.description);
			ImGui::Spacing();

			ImGui::TextUnformatted(text.website_label);
			ImGui::SameLine();
			ImGui::TextLinkOpenURL("https://hoyosha.de/");

			ImGui::TextUnformatted(text.repo_label);
			ImGui::SameLine();
			ImGui::TextLinkOpenURL("https://github.com/DuolaD/HoYoShade");
		}

		ImGui::PopTextWrapPos();
	}
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD fdwReason, LPVOID)
{
	switch (fdwReason)
	{
	case DLL_PROCESS_ATTACH:
		DisableThreadLibraryCalls(hModule);
		if (!reshade::register_addon(hModule))
			return FALSE;
		reshade::register_overlay("###about", draw_about_overlay);
		break;
	case DLL_PROCESS_DETACH:
		reshade::unregister_overlay("###about", draw_about_overlay);
		reshade::unregister_addon(hModule);
		break;
	}

	return TRUE;
}
