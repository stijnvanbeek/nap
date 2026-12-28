#pragma once

#include <utility/dllexport.h>
#include <rtti/object.h>
#include <nap/resource.h>
#include <rapidjson/document.h>

#include <string>
#include <vector>

namespace nap
{

	/**
	 * Base class for all Setting objects
	 */
	class SettingBase
	{
		RTTI_ENABLE()

	public:
		SettingBase() = default;

		SettingBase(SettingBase&) = delete;
		SettingBase& operator=(const SettingBase&) = delete;
		SettingBase(SettingBase&&) = delete;
		SettingBase& operator=(SettingBase&&) = delete;
	};


	/**
	 * Typed Setting object, for primitive setting types and vectors of primitive types
	 * @tparam T Primitive data type or vector of primitives of the setting
	 */
	template <typename T>
	class NAPAPI Setting : public SettingBase
	{
		RTTI_ENABLE(SettingBase)

	public:
		Setting() = default;

		T mValue; ///< Property: 'Value' Value of the setting
	};


	/**
	 * Container setting object holding any number of other settings of any type
	 */
	class NAPAPI SettingGroup : public SettingBase
	{
		RTTI_ENABLE(SettingBase)

	public:
		/**
		 * Find a datatype setting within the container
		 * @tparam T The datatype of the setting to find
		 * @param name The name of the setting to find
		 * @return Pointer to the found setting, nullptr if no setting with this name and type was found.
		 */
		template <typename T>
		Setting<T>* find(const std::string& name);

		/**
		 * Sets the value of a specified setting. If the setting does not exist yet, it will be created.
		 * @tparam T Primitive datatype of the setting
		 * @param name Name of the setting
		 * @param value New value for the setting
		 */
		template <typename T>
		void set(const std::string& name, const T& value);

        /**
         * Tries to find a setting. If it doesn't exist it will be created and given a default value.
         * @tparam T Primitive datatype of the setting
         * @param name Name of the setting
         * @defaultValue Default value of the new setting when it is created.
         * @return
         */
        template <typename T>
        Setting<T>* getOrCreate(const std::string& name, const T& defaultValue);

		/**
		 * Tries to find an existing SettingGroup within this group.
		 * If the group does not exist it will be created.
		 * @param name Name of the group
		 * @return Pointer to the requested group
		 */
		SettingGroup* getOrCreateGroup(const std::string& name);

		/**
		 * Remove setting.
		 * @param name Name of the setting to be removed.
		 */
		void remove(const std::string& name);

		/**
		 * Rename a setting within the group, preserving the setting object itself.
		 * @param oldName Current name of the setting.
		 * @param newName New name of the setting.
		 * @return True when a setting with oldName was found and renamed, false when
		 * no setting with oldName exists or newName is already in use.
		 */
		bool rename(const std::string& oldName, const std::string& newName);

		/**
		 * @return Number of settings in the group
		 */
		int getSize() const { return mSettings.size(); }

		// Map behaviour
		std::map<std::string, std::unique_ptr<SettingBase>>::iterator begin() { return mSettings.begin(); }
		std::map<std::string, std::unique_ptr<SettingBase>>::iterator end() { return mSettings.end(); }
		std::map<std::string, std::unique_ptr<SettingBase>>::const_iterator begin() const { return mSettings.begin(); }
		std::map<std::string, std::unique_ptr<SettingBase>>::const_iterator end() const { return mSettings.end(); }

		/**
		 * Access a setting by name. Does not create the setting if it does not exist yet.
		 * @param name Name of the setting
		 * @return Pointer to the setting at the given name, nullptr if no such setting exists.
		 */
		SettingBase* operator[](const std::string& name) { auto it = mSettings.find(name); return it == mSettings.end() ? nullptr : it->second.get(); }
		const SettingBase* operator[](const std::string& name) const { auto it = mSettings.find(name); return it == mSettings.end() ? nullptr : it->second.get(); }

		/**
		 * Tries to retrieve setting from the group
		 * @tparam T Datatype of the setting
		 * @param name Name of the setting
		 * @return Pointer to the setting if found with specified type, otherwise nullptr.
		 */
		template <typename T>
		Setting<T>* get(const std::string& name) const
		{
			auto it = mSettings.find(name);
			if (it == mSettings.end())
				return nullptr;
			return rtti_cast<Setting<T>>(it->second.get());
		}

		/**
		 * Read the group from a rapidjson object tree
		 * @param object Rapidjson object tree. Can be the document root.
		 */
		void readFromJson(rapidjson::Value& object);

		/**
		 * Write the group to a rapidjson object tree
		 * @param object Empty rapidjson object that will contain the settings within this group. Can also be the rapidjson document root.
		 * @param allocator
		 */
		void writeToJson(rapidjson::Value& object, rapidjson::Document::AllocatorType& allocator);

	private:
		std::map<std::string, std::unique_ptr<SettingBase>> mSettings;
	};


	// Setting type definitions
	using SettingFloat = Setting<float>;
	using SettingInt = Setting<int>;
	using SettingBool = Setting<bool>;
	using SettingString = Setting<std::string>;

	// Vector setting type definitions
	using SettingVectorFloat = Setting<std::vector<float>>;
	using SettingVectorInt = Setting<std::vector<int>>;
	using SettingVectorBool = Setting<std::vector<bool>>;
	using SettingVectorString = Setting<std::vector<std::string>>;

	// Use this macro to rtti define Setting types
	#define RTTI_DEFINE_SETTING(Type) \
		RTTI_BEGIN_CLASS(Type) \
    		RTTI_PROPERTY("Value", &Type::mValue, nap::rtti::EPropertyMetaData::Required) \
		RTTI_END_CLASS


	template <typename T>
	Setting<T>* SettingGroup::find(const std::string& name)
	{
		auto it = mSettings.find(name);
		if (it != mSettings.end())
			return rtti_cast<Setting<T>>(it->second.get());
		else
			return nullptr;
	}


    template <typename T>
    Setting<T>* SettingGroup::getOrCreate(const std::string& name, const T& defaultValue)
    {
        auto setting = find<T>(name);
        if (setting == nullptr)
        {
            std::unique_ptr<Setting<T>> newSetting = std::make_unique<Setting<T>>();
            newSetting->mValue = defaultValue;
            auto result = newSetting.get();
            mSettings[name] = std::move(newSetting);
            return result;
        }
        return setting;
    }


    template <typename T>
	void SettingGroup::set(const std::string& name, const T& value)
	{
		auto setting = find<T>(name);
		if (setting == nullptr)
		{
			std::unique_ptr<Setting<T>> newSetting = std::make_unique<Setting<T>>();
			newSetting->mValue = value;
			mSettings[name] = std::move(newSetting);
		}
		else
			setting->mValue = value;
	}


}
