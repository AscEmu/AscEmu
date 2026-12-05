/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "WDBStructures.hpp"
#include "WDBStructuresRaw.hpp"

namespace WDB
{
    template <std::size_t N>
    struct FixedString
    {
        char value[N]{};

        constexpr FixedString(char const (&str)[N])
        {
            std::copy_n(str, N, value);
        }

        constexpr std::string_view view() const noexcept { return {value, N - 1}; }
    };

    template <FixedString Stem>
    struct StandardDbcFile
    {
        static constexpr auto dbcName = []() {
            char buf[Stem.view().size() + 5]{};
            std::copy_n(Stem.value, Stem.view().size(), buf);
            std::copy_n(".dbc", 5, buf + Stem.view().size());
            return FixedString(buf);
        }();

        static constexpr auto db2Name = []() {
            char buf[Stem.view().size() + 5]{};
            std::copy_n(Stem.value, Stem.view().size(), buf);
            std::copy_n(".db2", 5, buf + Stem.view().size());
            return FixedString(buf);
        }();

        [[nodiscard]] static constexpr std::string_view getFilename(WoW::Expansion expansion) noexcept
        {
            if (expansion >= WoW::Expansion::_WoD)
                return db2Name.view();
            return dbcName.view();
        }
    };

    struct UnsupportedVersion {};

    template <typename T> struct DbcTraits;

    template <typename ClassicLayout, typename TbcLayout, typename WotlkLayout, typename CataLayout, typename MopLayout,
              typename WodLayout = UnsupportedVersion,
              typename LegionLayout = UnsupportedVersion>

    struct DbcVersionLayouts
    {
        using classic = ClassicLayout;
        using tbc = TbcLayout;
        using wotlk = WotlkLayout;
        using cata = CataLayout;
        using mop = MopLayout;
        using wod = WodLayout;
        using legion = LegionLayout;
    };

    template <>
    struct DbcTraits<Structures::AchievementEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::AchievementEntryWotlk,
            Structures::Raw::AchievementEntryCata,
            Structures::Raw::AchievementEntryMop>,
        StandardDbcFile<"Achievement">
    {};

    template <>
    struct DbcTraits<Structures::AchievementCategoryEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::AchievementCategoryEntryMop>,
        StandardDbcFile<"Achievement_Category">
    {};

    template <>
    struct DbcTraits<Structures::AchievementCriteriaEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::AchievementCriteriaEntryWotlk,
            Structures::Raw::AchievementCriteriaEntryCata,
            Structures::Raw::AchievementCriteriaEntryMop>,
        StandardDbcFile<"Achievement_Criteria">
    {};

    template <>
    struct DbcTraits<Structures::CriteriaEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::CriteriaEntryMop>,
        StandardDbcFile<"Criteria">
    {};

    template <>
    struct DbcTraits<Structures::CriteriaTreeEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::CriteriaTreeEntryMop>,
        StandardDbcFile<"CriteriaTree">
    {};

    template <>
    struct DbcTraits<Structures::CurrencyTypesEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::CurrencyTypesEntryWotlk,
            Structures::Raw::CurrencyTypesEntryCata,
            Structures::Raw::CurrencyTypesEntryMop>,
        StandardDbcFile<"CurrencyTypes">
    {};

    template <>
    struct DbcTraits<Structures::FriendshipRepReactionEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::FriendshipRepReactionEntryMop>,
        StandardDbcFile<"FriendshipRepReaction">
    {};

    template <>
    struct DbcTraits<Structures::FriendshipReputationEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::FriendshipReputationEntryMop>,
        StandardDbcFile<"FriendshipReputation">
    {};

    template <>
    struct DbcTraits<Structures::ModifierTreeEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::ModifierTreeEntryMop>,
        StandardDbcFile<"ModifierTree">
    {};

    template <>
    struct DbcTraits<Structures::PlayerConditionEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::PlayerConditionEntryMop>,
        StandardDbcFile<"PlayerCondition">
    {};

    template <>
    struct DbcTraits<Structures::WorldStateExpressionEntry> :
        DbcVersionLayouts<UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, UnsupportedVersion, Structures::Raw::WorldStateExpressionEntryMop>,
        StandardDbcFile<"WorldStateExpression">
    {};

    template <>
    struct DbcTraits<Structures::AreaGroupEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::AreaGroupEntryWotlkCataMop,
            Structures::Raw::AreaGroupEntryWotlkCataMop,
            Structures::Raw::AreaGroupEntryWotlkCataMop>,
        StandardDbcFile<"AreaGroup">
    {};

    template <>
    struct DbcTraits<Structures::AreaTableEntry> :
        DbcVersionLayouts<
            Structures::Raw::AreaTableEntryClassic,
            Structures::Raw::AreaTableEntryTbc,
            Structures::Raw::AreaTableEntryWotlk,
            Structures::Raw::AreaTableEntryCata,
            Structures::Raw::AreaTableEntryMop>,
        StandardDbcFile<"AreaTable">
    {};

    template <>
    struct DbcTraits<Structures::AreaTriggerEntry> :
        DbcVersionLayouts<
            Structures::Raw::AreaTriggerEntryClassic,
            Structures::Raw::AreaTriggerEntryTbc,
            Structures::Raw::AreaTriggerEntryWotlk,
            Structures::Raw::AreaTriggerEntryCata,
            Structures::Raw::AreaTriggerEntryMop>,
        StandardDbcFile<"AreaTrigger">
    {};

    template <>
    struct DbcTraits<Structures::AuctionHouseEntry> :
        DbcVersionLayouts<
            Structures::Raw::AuctionHouseEntryClassic,
            Structures::Raw::AuctionHouseEntryTbc,
            Structures::Raw::AuctionHouseEntryWotlk,
            Structures::Raw::AuctionHouseEntryCata,
            Structures::Raw::AuctionHouseEntryMop>,
        StandardDbcFile<"AuctionHouse">
    {};

    template <>
    struct DbcTraits<Structures::BankBagSlotPricesEntry> :
        DbcVersionLayouts<
            Structures::Raw::BankBagSlotPricesEntryClassic,
            Structures::Raw::BankBagSlotPricesEntryTbc,
            Structures::Raw::BankBagSlotPricesEntryWotlk,
            Structures::Raw::BankBagSlotPricesEntryCata,
            Structures::Raw::BankBagSlotPricesEntryMop>,
        StandardDbcFile<"BankBagSlotPrices">
    {};

    template <>
    struct DbcTraits<Structures::BannedAddOnsEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            UnsupportedVersion, // TBC
            UnsupportedVersion, // WotLK
            Structures::Raw::BannedAddOnsEntryCata,
            Structures::Raw::BannedAddOnsEntryMop>,
        StandardDbcFile<"BannedAddOns">
    {};

    template <>
    struct DbcTraits<Structures::BarberShopStyleEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            UnsupportedVersion, // TBC
            Structures::Raw::BarberShopStyleEntryWotlkCataMop,
            Structures::Raw::BarberShopStyleEntryWotlkCataMop,
            Structures::Raw::BarberShopStyleEntryWotlkCataMop>,
        StandardDbcFile<"BarberShopStyle">
    {};

    template <>
    struct DbcTraits<Structures::ChatChannelsEntry>
        : DbcVersionLayouts<
              Structures::Raw::ChatChannelsEntryClassic,
              Structures::Raw::ChatChannelsEntryTbc,
              Structures::Raw::ChatChannelsEntryWotlk,
              Structures::Raw::ChatChannelsEntryCata,
              Structures::Raw::ChatChannelsEntryMop>,
          StandardDbcFile<"ChatChannels">
    {};

    template <>
    struct DbcTraits<Structures::CharStartOutfitEntry> :
        DbcVersionLayouts<
            Structures::Raw::CharStartOutfitEntryClassic,
            Structures::Raw::CharStartOutfitEntryTbc,
            Structures::Raw::CharStartOutfitEntryWotlk,
            Structures::Raw::CharStartOutfitEntryCata,
            Structures::Raw::CharStartOutfitEntryMop>,
        StandardDbcFile<"CharStartOutfit">
    {};

    template <>
    struct DbcTraits<Structures::CharTitlesEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            Structures::Raw::CharTitlesEntryTbcWotlk,
            Structures::Raw::CharTitlesEntryTbcWotlk,
            Structures::Raw::CharTitlesEntryCataMop,
            Structures::Raw::CharTitlesEntryCataMop>,
        StandardDbcFile<"CharTitles">
    {};

    template <>
    struct DbcTraits<Structures::ChrClassesEntry> :
        DbcVersionLayouts<
            Structures::Raw::ChrClassesEntryClassic,
            Structures::Raw::ChrClassesEntryTbc,
            Structures::Raw::ChrClassesEntryWotlk,
            Structures::Raw::ChrClassesEntryCata,
            Structures::Raw::ChrClassesEntryMop>,
        StandardDbcFile<"ChrClasses">
    {};

    template <>
    struct DbcTraits<Structures::ChrPowerTypesEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::ChrPowerTypesEntryCata,
            Structures::Raw::ChrPowerTypesEntryMop>,
        StandardDbcFile<"ChrClassesXPowerTypes">
    {};

    template <>
    struct DbcTraits<Structures::ChrRacesEntry> :
        DbcVersionLayouts<
            Structures::Raw::ChrRacesEntryClassic,
            Structures::Raw::ChrRacesEntryTbc,
            Structures::Raw::ChrRacesEntryWotlk,
            Structures::Raw::ChrRacesEntryCata,
            Structures::Raw::ChrRacesEntryMop>,
        StandardDbcFile<"ChrRaces">
    {};

    template <>
    struct DbcTraits<Structures::CreatureDisplayInfoEntry> :
        DbcVersionLayouts<
            Structures::Raw::CreatureDisplayInfoEntryClassic,
            Structures::Raw::CreatureDisplayInfoEntryTbc,
            Structures::Raw::CreatureDisplayInfoEntryWotlk,
            Structures::Raw::CreatureDisplayInfoEntryCata,
            Structures::Raw::CreatureDisplayInfoEntryMop>,
        StandardDbcFile<"CreatureDisplayInfo">
    {};

    template <>
    struct DbcTraits<Structures::CreatureDisplayInfoExtraEntry> :
        DbcVersionLayouts<
            Structures::Raw::CreatureDisplayInfoExtraEntryClassic,
            Structures::Raw::CreatureDisplayInfoExtraEntryTbc,
            Structures::Raw::CreatureDisplayInfoExtraEntryWotlk,
            Structures::Raw::CreatureDisplayInfoExtraEntryCata,
            Structures::Raw::CreatureDisplayInfoExtraEntryMop>,
        StandardDbcFile<"CreatureDisplayInfoExtra">
    {};

    template <>
    struct DbcTraits<Structures::CreatureFamilyEntry> :
        DbcVersionLayouts<
            Structures::Raw::CreatureFamilyEntryClassic,
            Structures::Raw::CreatureFamilyEntryTbc,
            Structures::Raw::CreatureFamilyEntryWotlk,
            Structures::Raw::CreatureFamilyEntryCata,
            Structures::Raw::CreatureFamilyEntryMop>,
        StandardDbcFile<"CreatureFamily">
    {};

    template <>
    struct DbcTraits<Structures::CreatureModelDataEntry> :
        DbcVersionLayouts<
            Structures::Raw::CreatureModelDataEntryClassic,
            Structures::Raw::CreatureModelDataEntryTbc,
            Structures::Raw::CreatureModelDataEntryWotlk,
            Structures::Raw::CreatureModelDataEntryCata,
            Structures::Raw::CreatureModelDataEntryMop>,
        StandardDbcFile<"CreatureModelData">
    {};

    template <>
    struct DbcTraits<Structures::CreatureSpellDataEntry> :
        DbcVersionLayouts<
            Structures::Raw::CreatureSpellDataEntryClassic,
            Structures::Raw::CreatureSpellDataEntryTbc,
            Structures::Raw::CreatureSpellDataEntryWotlk,
            Structures::Raw::CreatureSpellDataEntryCata,
            Structures::Raw::CreatureSpellDataEntryMop>,
        StandardDbcFile<"CreatureSpellData">
    {};

    template <>
    struct DbcTraits<Structures::FactionEntry> :
        DbcVersionLayouts<
            Structures::Raw::FactionEntryClassic,
            Structures::Raw::FactionEntryTbc,
            Structures::Raw::FactionEntryWotlk,
            Structures::Raw::FactionEntryCata,
            Structures::Raw::FactionEntryMop>,
        StandardDbcFile<"Faction">
    {};

    template <>
    struct DbcTraits<Structures::DurabilityCostsEntry> :
        DbcVersionLayouts<
            Structures::Raw::DurabilityCostsEntryClassic,
            Structures::Raw::DurabilityCostsEntryTbc,
            Structures::Raw::DurabilityCostsEntryWotlk,
            Structures::Raw::DurabilityCostsEntryCata,
            Structures::Raw::DurabilityCostsEntryMop>,
        StandardDbcFile<"DurabilityCosts">
    {};

    template <>
    struct DbcTraits<Structures::DurabilityQualityEntry> :
        DbcVersionLayouts<
            Structures::Raw::DurabilityQualityEntryClassic,
            Structures::Raw::DurabilityQualityEntryTbc,
            Structures::Raw::DurabilityQualityEntryWotlk,
            Structures::Raw::DurabilityQualityEntryCata,
            Structures::Raw::DurabilityQualityEntryMop>,
        StandardDbcFile<"DurabilityQuality">
    {};

    template <>
    struct DbcTraits<Structures::EmotesTextEntry> :
        DbcVersionLayouts<
            Structures::Raw::EmotesTextEntryClassic,
            Structures::Raw::EmotesTextEntryTbc,
            Structures::Raw::EmotesTextEntryWotlk,
            Structures::Raw::EmotesTextEntryCata,
            Structures::Raw::EmotesTextEntryMop>,
        StandardDbcFile<"EmotesText">
    {};

    template <>
    struct DbcTraits<Structures::FactionTemplateEntry> :
        DbcVersionLayouts<
            Structures::Raw::FactionTemplateEntryAll,
            Structures::Raw::FactionTemplateEntryAll,
            Structures::Raw::FactionTemplateEntryAll,
            Structures::Raw::FactionTemplateEntryAll,
            Structures::Raw::FactionTemplateEntryAll>,
        StandardDbcFile<"FactionTemplate">
    {};

    template <>
    struct DbcTraits<Structures::GameObjectDisplayInfoEntry> :
        DbcVersionLayouts<
            Structures::Raw::GameObjectDisplayInfoEntryClassic,
            Structures::Raw::GameObjectDisplayInfoEntryTbc,
            Structures::Raw::GameObjectDisplayInfoEntryWotlk,
            Structures::Raw::GameObjectDisplayInfoEntryCata,
            Structures::Raw::GameObjectDisplayInfoEntryMop>,
        StandardDbcFile<"GameObjectDisplayInfo">
    {};

    template <>
    struct DbcTraits<Structures::GemPropertiesEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            Structures::Raw::GemPropertiesEntryTbcWotlkCataMop,
            Structures::Raw::GemPropertiesEntryTbcWotlkCataMop,
            Structures::Raw::GemPropertiesEntryTbcWotlkCataMop,
            Structures::Raw::GemPropertiesEntryTbcWotlkCataMop>,
        StandardDbcFile<"GemProperties">
    {};

    template <>
    struct DbcTraits<Structures::HolidaysEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::HolidaysEntryWotlkCata,
            Structures::Raw::HolidaysEntryWotlkCata,
            Structures::Raw::HolidaysEntryMop>,
        StandardDbcFile<"Holidays">
    {};

    template <>
    struct DbcTraits<Structures::ItemDisplayInfoEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            Structures::Raw::ItemDisplayInfoEntryTbc,
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion>,
        StandardDbcFile<"ItemDisplayInfo">
    {};

    template <>
    struct DbcTraits<Structures::ItemEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            Structures::Raw::ItemEntryTbc,
            Structures::Raw::ItemEntryWotlk,
            Structures::Raw::ItemEntryCata,
            Structures::Raw::ItemEntryMop>
    {
        [[nodiscard]] static constexpr std::string_view getFilename(WoW::Expansion expansion) noexcept
        {
            if (expansion >= WoW::Expansion::_Cata)
                return "Item.db2";
            return "Item.dbc";
        }
    };

    template <>
    struct DbcTraits<Structures::ItemExtendedCostEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            Structures::Raw::ItemExtendedCostEntryTbc,
            Structures::Raw::ItemExtendedCostEntryWotlk,
            Structures::Raw::ItemExtendedCostEntryCataMop,
            Structures::Raw::ItemExtendedCostEntryCataMop>
    {
        [[nodiscard]] static constexpr std::string_view getFilename(WoW::Expansion expansion) noexcept
        {
            if (expansion >= WoW::Expansion::_Cata)
                return "ItemExtendedCost.db2";
            return "ItemExtendedCost.dbc";
        }
    };

    template <>
    struct DbcTraits<Structures::ItemLimitCategoryEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::ItemLimitCategoryEntryWotlkCataMop,
            Structures::Raw::ItemLimitCategoryEntryWotlkCataMop,
            Structures::Raw::ItemLimitCategoryEntryWotlkCataMop>,
        StandardDbcFile<"ItemLimitCategory">
    {};

    template <>
    struct DbcTraits<Structures::ItemRandomSuffixEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            Structures::Raw::ItemRandomSuffixEntryTbcWotlk,
            Structures::Raw::ItemRandomSuffixEntryTbcWotlk,
            Structures::Raw::ItemRandomSuffixEntryCataMop,
            Structures::Raw::ItemRandomSuffixEntryCataMop>,
        StandardDbcFile<"ItemRandomSuffix">
    {};

    template <>
    struct DbcTraits<Structures::ItemReforgeEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::ItemReforgeEntryCata,
            UnsupportedVersion>,
        StandardDbcFile<"ItemReforge">
    {};

    template <>
    struct DbcTraits<Structures::ItemSetEntry> :
        DbcVersionLayouts<
            Structures::Raw::ItemSetEntryClassic,
            Structures::Raw::ItemSetEntryTbc,
            Structures::Raw::ItemSetEntryWotlk,
            Structures::Raw::ItemSetEntryCata,
            Structures::Raw::ItemSetEntryMop>,
        StandardDbcFile<"ItemSet">
    {};

    template <>
    struct DbcTraits<Structures::MailTemplateEntry> :
        DbcVersionLayouts<
            Structures::Raw::MailTemplateEntryClassic,
            Structures::Raw::MailTemplateEntryTbcWotlkCataMop,
            Structures::Raw::MailTemplateEntryTbcWotlkCataMop,
            Structures::Raw::MailTemplateEntryTbcWotlkCataMop,
            Structures::Raw::MailTemplateEntryTbcWotlkCataMop>,
        StandardDbcFile<"MailTemplate">
    {};

    template <>
    struct DbcTraits<Structures::MapDifficultyEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            UnsupportedVersion, // TBC
            Structures::Raw::MapDifficultyEntryWotlkCataMop,
            Structures::Raw::MapDifficultyEntryWotlkCataMop,
            Structures::Raw::MapDifficultyEntryWotlkCataMop>,
        StandardDbcFile<"MapDifficulty">
    {};

    template <>
    struct DbcTraits<Structures::MapEntry> :
        DbcVersionLayouts<
            Structures::Raw::MapEntryClassic,
            Structures::Raw::MapEntryTbc,
            Structures::Raw::MapEntryWotlk,
            Structures::Raw::MapEntryCataMop,
            Structures::Raw::MapEntryCataMop>,
        StandardDbcFile<"Map">
    {};

    template <>
    struct DbcTraits<Structures::SkillLineEntry> :
        DbcVersionLayouts<
            Structures::Raw::SkillLineEntryClassic,
            Structures::Raw::SkillLineEntryTbc,
            Structures::Raw::SkillLineEntryWotlk,
            Structures::Raw::SkillLineEntryCataMop,
            Structures::Raw::SkillLineEntryCataMop>,
        StandardDbcFile<"SkillLine">
    {};

    template <>
    struct DbcTraits<Structures::SpellEntry> :
        DbcVersionLayouts<
            Structures::Raw::SpellEntryClassic,
            Structures::Raw::SpellEntryTbc,
            Structures::Raw::SpellEntryWotlk,
            Structures::Raw::SpellEntryCata,
            Structures::Raw::SpellEntryMop>,
        StandardDbcFile<"Spell">
    {};

    template <>
    struct DbcTraits<Structures::SpellAuraOptionsEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellAuraOptionsEntryCata,
            Structures::Raw::SpellAuraOptionsEntryMop>,
        StandardDbcFile<"SpellAuraOptions">
    {};

    template <>
    struct DbcTraits<Structures::SpellItemEnchantmentEntry> :
        DbcVersionLayouts<
            Structures::Raw::SpellItemEnchantmentEntryClassic,
            Structures::Raw::SpellItemEnchantmentEntryTbc,
            Structures::Raw::SpellItemEnchantmentEntryWotlk,
            Structures::Raw::SpellItemEnchantmentEntryCata,
            Structures::Raw::SpellItemEnchantmentEntryMop>,
        StandardDbcFile<"SpellItemEnchantment">
    {};

    template <>
    struct DbcTraits<Structures::SpellMiscEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellMiscEntryMop>,
        StandardDbcFile<"SpellMisc">
    {};

    template <>
    struct DbcTraits<Structures::SpellPowerEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellPowerEntryCata,
            Structures::Raw::SpellPowerEntryMop>,
        StandardDbcFile<"SpellPower">
    {};

    template <>
    struct DbcTraits<Structures::SpellRangeEntry> :
        DbcVersionLayouts<
            Structures::Raw::SpellRangeEntryClassicTbc,
            Structures::Raw::SpellRangeEntryClassicTbc,
            Structures::Raw::SpellRangeEntryWotlkCataMop,
            Structures::Raw::SpellRangeEntryWotlkCataMop,
            Structures::Raw::SpellRangeEntryWotlkCataMop>,
        StandardDbcFile<"SpellRange">
    {};

    template <>
    struct DbcTraits<Structures::SpellShapeshiftFormEntry> :
        DbcVersionLayouts<
            Structures::Raw::SpellShapeshiftFormEntryClassic,
            Structures::Raw::SpellShapeshiftFormEntryTbcWotlkCataMop,
            Structures::Raw::SpellShapeshiftFormEntryTbcWotlkCataMop,
            Structures::Raw::SpellShapeshiftFormEntryTbcWotlkCataMop,
            Structures::Raw::SpellShapeshiftFormEntryTbcWotlkCataMop>,
        StandardDbcFile<"SpellShapeshiftForm">
    {};

    template <>
    struct DbcTraits<Structures::StableSlotPricesEntry> :
        DbcVersionLayouts<
            Structures::Raw::StableSlotPricesEntryClassicTbcWotlk,
            Structures::Raw::StableSlotPricesEntryClassicTbcWotlk,
            Structures::Raw::StableSlotPricesEntryClassicTbcWotlk,
            UnsupportedVersion, // Cata
            UnsupportedVersion>, // MoP
        StandardDbcFile<"StableSlotPrices">
    {};

    template <>
    struct DbcTraits<Structures::TalentEntry> :
        DbcVersionLayouts<
            Structures::Raw::TalentEntryClassicTbcWotlkCata,
            Structures::Raw::TalentEntryClassicTbcWotlkCata,
            Structures::Raw::TalentEntryClassicTbcWotlkCata,
            Structures::Raw::TalentEntryClassicTbcWotlkCata,
            Structures::Raw::TalentEntryMop>,
        StandardDbcFile<"Talent">
    {};

    template <>
    struct DbcTraits<Structures::TaxiNodesEntry> :
        DbcVersionLayouts<
            Structures::Raw::TaxiNodesEntryClassic,
            Structures::Raw::TaxiNodesEntryTbc,
            Structures::Raw::TaxiNodesEntryWotlk,
            Structures::Raw::TaxiNodesEntryCata,
            Structures::Raw::TaxiNodesEntryMop>,
        StandardDbcFile<"TaxiNodes">
    {};

    template <>
    struct DbcTraits<Structures::TaxiPathNodeEntry> :
        DbcVersionLayouts<
            Structures::Raw::TaxiPathNodeEntryClassic,
            Structures::Raw::TaxiPathNodeEntryTbcWotlkCataMop,
            Structures::Raw::TaxiPathNodeEntryTbcWotlkCataMop,
            Structures::Raw::TaxiPathNodeEntryTbcWotlkCataMop,
            Structures::Raw::TaxiPathNodeEntryTbcWotlkCataMop>,
        StandardDbcFile<"TaxiPathNode">
    {};

    template <>
    struct DbcTraits<Structures::TotemCategoryEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            Structures::Raw::TotemCategoryEntryTbcWotlkCataMop,
            Structures::Raw::TotemCategoryEntryTbcWotlkCataMop,
            Structures::Raw::TotemCategoryEntryTbcWotlkCataMop,
            Structures::Raw::TotemCategoryEntryTbcWotlkCataMop>,
        StandardDbcFile<"TotemCategory">
    {};

    template <>
    struct DbcTraits<Structures::WorldMapAreaEntry> :
        DbcVersionLayouts<
            UnsupportedVersion, // Classic
            Structures::Raw::WorldMapAreaEntryTbcWotlkCataMop,
            Structures::Raw::WorldMapAreaEntryTbcWotlkCataMop,
            Structures::Raw::WorldMapAreaEntryTbcWotlkCataMop,
            Structures::Raw::WorldMapAreaEntryTbcWotlkCataMop>,
        StandardDbcFile<"WorldMapArea">
    {};

    //////////////////////////////////////////////////////////////////////////////////////////
    // id indexed containers

    template <>
    struct DbcTraits<Structures::DungeonEncounterEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::DungeonEncounterEntryWotlk,
            Structures::Raw::DungeonEncounterEntryCataMop,
            Structures::Raw::DungeonEncounterEntryCataMop>,
        StandardDbcFile<"DungeonEncounter">
    {};

    template <>
    struct DbcTraits<Structures::ItemRandomPropertiesEntry> :
        DbcVersionLayouts<
            Structures::Raw::ItemRandomPropertiesEntryClassic,
            Structures::Raw::ItemRandomPropertiesEntryTbcWotlk,
            Structures::Raw::ItemRandomPropertiesEntryTbcWotlk,
            Structures::Raw::ItemRandomPropertiesEntryCataMop,
            Structures::Raw::ItemRandomPropertiesEntryCataMop>,
        StandardDbcFile<"ItemRandomProperties">
    {};

    template <>
    struct DbcTraits<Structures::LFGDungeonEntry> :
        DbcVersionLayouts<
            Structures::Raw::LfgDungeonEntryClassic,
            Structures::Raw::LfgDungeonEntryTbcWotlk,
            Structures::Raw::LfgDungeonEntryTbcWotlk,
            Structures::Raw::LfgDungeonEntryCataMop,
            Structures::Raw::LfgDungeonEntryCataMop>,
        StandardDbcFile<"LFGDungeons">
    {};

    template <>
    struct DbcTraits<Structures::ScalingStatValuesEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::ScalingStatValuesEntryWotlk,
            Structures::Raw::ScalingStatValuesEntryCata,
            Structures::Raw::ScalingStatValuesEntryMop>,
        StandardDbcFile<"ScalingStatValues">
    {};

    template <>
    struct DbcTraits<Structures::SpellEffectEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellEffectEntryCata,
            Structures::Raw::SpellEffectEntryMop>,
        StandardDbcFile<"SpellEffect">
    {};

    template <>
    struct DbcTraits<Structures::SpellReagentsEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellReagentsEntryCata,
            Structures::Raw::SpellReagentsEntryMop>
    {
        [[nodiscard]] static constexpr std::string_view getFilename(WoW::Expansion expansion) noexcept
        {
            if (expansion >= WoW::Expansion::_Mop)
                return "SpellReagents.db2";
            return "SpellReagents.dbc";
        }
    };

    template <>
    struct DbcTraits<Structures::SpellRuneCostEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellRuneCostEntryWotlkCata,
            Structures::Raw::SpellRuneCostEntryWotlkCata,
            Structures::Raw::SpellRuneCostEntryMop>,
        StandardDbcFile<"SpellRuneCost">
    {};

    template <>
    struct DbcTraits<Structures::SpellScalingEntry> :
        DbcVersionLayouts<
            UnsupportedVersion,
            UnsupportedVersion,
            UnsupportedVersion,
            Structures::Raw::SpellScalingEntryCata,
            Structures::Raw::SpellScalingEntryMop>,
        StandardDbcFile<"SpellScaling">
    {};

    template <>
    struct DbcTraits<Structures::TalentTabEntry> :
        DbcVersionLayouts<
            Structures::Raw::TalentTabEntryClassicTbc,
            Structures::Raw::TalentTabEntryClassicTbc,
            Structures::Raw::TalentTabEntryWotlk,
            Structures::Raw::TalentTabEntryCata,
            UnsupportedVersion>,
        StandardDbcFile<"TalentTab">
    {};
}
