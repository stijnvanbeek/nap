#include "Settings.h"

#include <utility/fileutils.h>

RTTI_BEGIN_CLASS(nap::SettingBase)
RTTI_END_CLASS

RTTI_BEGIN_CLASS(nap::SettingGroup)
RTTI_END_CLASS

RTTI_DEFINE_SETTING(nap::SettingFloat)
RTTI_DEFINE_SETTING(nap::SettingInt)
RTTI_DEFINE_SETTING(nap::SettingBool)
RTTI_DEFINE_SETTING(nap::SettingString)
RTTI_DEFINE_SETTING(nap::SettingVectorFloat)
RTTI_DEFINE_SETTING(nap::SettingVectorInt)
RTTI_DEFINE_SETTING(nap::SettingVectorBool)
RTTI_DEFINE_SETTING(nap::SettingVectorString)

namespace nap
{

	SettingGroup* SettingGroup::getOrCreateGroup(const std::string& name)
	{
		auto it = mSettings.find(name);
		SettingGroup* result = nullptr;
		if (it != mSettings.end())
			result = rtti_cast<SettingGroup>(it->second.get());

		if (result == nullptr)
		{
			auto newGroup = std::make_unique<SettingGroup>();
			result = newGroup.get();
			mSettings[name] = std::move(newGroup);
		}

		return result;
	}


	void SettingGroup::remove(const std::string &name)
	{
		mSettings.erase(name);
	}


	bool SettingGroup::rename(const std::string& oldName, const std::string& newName)
	{
		if (oldName == newName || mSettings.find(newName) != mSettings.end())
			return false;
		auto node = mSettings.extract(oldName);
		if (node.empty())
			return false;
		node.key() = newName;
		mSettings.insert(std::move(node));
		return true;
	}


	void SettingGroup::readFromJson(rapidjson::Value& object)
	{
		for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it)
		{
			auto& value = it->value;
			if (value.IsObject())
			{
				auto newSetting = std::make_unique<SettingGroup>();
				newSetting->readFromJson(value);
				mSettings[it->name.GetString()] = std::move(newSetting);
			}
			else if (value.IsFloat())
			{
				auto newSetting = std::make_unique<SettingFloat>();
				newSetting->mValue = value.GetFloat();
				mSettings[it->name.GetString()] = std::move(newSetting);
			}
			else if (value.IsInt())
			{
				auto newSetting = std::make_unique<SettingInt>();
				newSetting->mValue = value.GetInt();
				mSettings[it->name.GetString()] = std::move(newSetting);
			}
			else if (value.IsBool())
			{
				auto newSetting = std::make_unique<SettingBool>();
				newSetting->mValue = value.GetBool();
				mSettings[it->name.GetString()] = std::move(newSetting);
			}
			else if (value.IsString())
			{
				auto newSetting = std::make_unique<SettingString>();
				newSetting->mValue = value.GetString();
				mSettings[it->name.GetString()] = std::move(newSetting);
			}
			else if (value.IsArray() && value.Size() > 0)
			{
				// The type of the vector setting is determined by the type of the first element.
				// Empty arrays are skipped, because their element type cannot be determined.
				const auto& first = value[0];
				if (first.IsFloat())
				{
					auto newSetting = std::make_unique<SettingVectorFloat>();
					for (rapidjson::SizeType i = 0; i < value.Size(); i++)
						newSetting->mValue.emplace_back(value[i].GetFloat());
					mSettings[it->name.GetString()] = std::move(newSetting);
				}
				else if (first.IsInt())
				{
					auto newSetting = std::make_unique<SettingVectorInt>();
					for (rapidjson::SizeType i = 0; i < value.Size(); i++)
						newSetting->mValue.emplace_back(value[i].GetInt());
					mSettings[it->name.GetString()] = std::move(newSetting);
				}
				else if (first.IsBool())
				{
					auto newSetting = std::make_unique<SettingVectorBool>();
					for (rapidjson::SizeType i = 0; i < value.Size(); i++)
						newSetting->mValue.emplace_back(value[i].GetBool());
					mSettings[it->name.GetString()] = std::move(newSetting);
				}
				else if (first.IsString())
				{
					auto newSetting = std::make_unique<SettingVectorString>();
					for (rapidjson::SizeType i = 0; i < value.Size(); i++)
						newSetting->mValue.emplace_back(value[i].GetString());
					mSettings[it->name.GetString()] = std::move(newSetting);
				}
			}
		}
	}


	void SettingGroup::writeToJson(rapidjson::Value& object, rapidjson::Document::AllocatorType& allocator)
	{
		for (auto& [name, setting] : mSettings)
		{
			if (setting->get_type().is_derived_from<SettingGroup>())
			{
				rapidjson::Value child(rapidjson::kObjectType);
				rtti_cast<SettingGroup>(setting.get())->writeToJson(child, allocator);
				object.AddMember(rapidjson::StringRef(name.c_str()), child, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingFloat>())
			{
				rapidjson::Value value(rtti_cast<SettingFloat>(setting.get())->mValue);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingInt>())
			{
				rapidjson::Value value(rtti_cast<SettingInt>(setting.get())->mValue);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingBool>())
			{
				rapidjson::Value value(rtti_cast<SettingBool>(setting.get())->mValue);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingString>())
			{
				rapidjson::Value value;
				auto& str = rtti_cast<SettingString>(setting.get())->mValue;
				value.SetString(str.c_str(), str.size(), allocator);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingVectorFloat>())
			{
				rapidjson::Value value(rapidjson::kArrayType);
				for (float element : rtti_cast<SettingVectorFloat>(setting.get())->mValue)
					value.PushBack(element, allocator);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingVectorInt>())
			{
				rapidjson::Value value(rapidjson::kArrayType);
				for (int element : rtti_cast<SettingVectorInt>(setting.get())->mValue)
					value.PushBack(element, allocator);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingVectorBool>())
			{
				rapidjson::Value value(rapidjson::kArrayType);
				for (bool element : rtti_cast<SettingVectorBool>(setting.get())->mValue)
					value.PushBack(element, allocator);
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
			else if (setting->get_type().is_derived_from<SettingVectorString>())
			{
				rapidjson::Value value(rapidjson::kArrayType);
				for (const std::string& element : rtti_cast<SettingVectorString>(setting.get())->mValue)
				{
					rapidjson::Value str;
					str.SetString(element.c_str(), element.size(), allocator);
					value.PushBack(str, allocator);
				}
				object.AddMember(rapidjson::StringRef(name.c_str()), value, allocator);
			}
		}
	}

}