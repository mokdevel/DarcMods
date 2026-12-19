//SDRC_DarcModsGlobalEditorAttributes.c

//------------------------------------------------------------------------------------------------
/*!
Game Master settings shown in the "DarcMods" tab of the game mode settings.
The attributes are listed in Configs/AttributeLists/Edit.conf with the category
Configs/AttributeCategories/DarcMods.conf.

Values are read and written on the server. When Scenario properties are closed with changes,
the changed values are applied and dc_missionConfig.json is saved once (ScheduleSave).
*/

//------------------------------------------------------------------------------------------------
class SDRC_DarcModsAttributeHelper
{
	//------------------------------------------------------------------------------------------------
	//! Return the running mission frame, or null if DarcMissions is not running (e.g., on a client).
	static SDRC_MissionFrame GetMissionFrame()
	{
		SCR_BaseGameMode baseGameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!baseGameMode)
			return null;

		return baseGameMode.missionFrame;
	}

	//------------------------------------------------------------------------------------------------
	//! Save the mission frame config once after the GM has confirmed Scenario properties. All changed
	//! attributes are written in the same frame, so the save is delayed a bit and done only once. The delay
	//! also lets the enemy faction weights be applied first (CommitPendingFactions, next frame).
	static void ScheduleSave()
	{
		GetGame().GetCallqueue().Remove(SaveConfig);
		GetGame().GetCallqueue().CallLater(SaveConfig, 100, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SaveConfig()
	{
		SDRC_MissionFrame frame = GetMissionFrame();
		if (frame)
			frame.SaveConfig();
	}

	//------------------------------------------------------------------------------------------------
	//! True if both lists have the same items in the same order
	static bool IsSameList(array<string> a, array<string> b)
	{
		if (!a || !b)
			return a == b;

		if (a.Count() != b.Count())
			return false;

		for (int i = 0; i < a.Count(); i++)
		{
			if (a[i] != b[i])
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! How many times a faction key is in the list
	static int CountFaction(notnull array<string> factions, string key)
	{
		int count = 0;
		foreach (string faction : factions)
		{
			if (faction == key)
				count++;
		}
		return count;
	}
}

//------------------------------------------------------------------------------------------------
/*!
"Enemy Factions" header row. Shows the faction weight sliders as its sub attributes (indented),
the same way "Automate weather" shows "Weather". The header is greyed out and always shows Yes:
it cannot be edited and does not change any setting.
*/
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_EnemyFactionsHeaderEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsGameMode(item))
			return null;

		if (!SDRC_DarcModsAttributeHelper.GetMissionFrame())
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(true);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		//Header only, nothing to write
	}

	//------------------------------------------------------------------------------------------------
	//! Disable the header itself (not editable, stays Yes) and mark all faction slots as sub attributes.
	//! SetAttributeAsSubAttribute() of the manager only handles the first attribute of a type, so the slots
	//! are handled one by one.
	override void UpdateInterlinkedVariables(SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, bool isInit = false)
	{
		if (!isInit || !manager)
			return;

		Enable(false);

		array<SCR_BaseEditorAttribute> attributes = {};
		manager.GetEditedAttributes(attributes);
		foreach (SCR_BaseEditorAttribute attribute : attributes)
		{
			if (SDRC_EnemyFactionWeightEditorAttribute.Cast(attribute))
				attribute.SetAsSubAttribute();
		}
	}
}

//------------------------------------------------------------------------------------------------
/*!
Weight of one faction in enemyFactions (0-10). The value is how many times the faction key is in the list,
e.g. ["FIA", "USSR", "USSR"] = FIA 1, USSR 2 -> 33% of missions FIA, 66% USSR.

Edit.conf lists this attribute once per slot (m_iFactionSlot 0, 1, 2, ...). Slot N is the Nth faction of the
faction manager. Slots without a faction are hidden. The slider label is the faction name.
*/
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_EnemyFactionWeightEditorAttribute : SCR_BaseValueListEditorAttribute
{
	[Attribute("0", desc: "Index of the faction in the faction manager")]
	protected int m_iFactionSlot;

	protected ref SCR_EditorAttributeUIInfo m_FactionUIInfo;	//UI info with the faction name as label

	//Changes from all slots are collected here and applied together once all attributes are written
	protected static ref array<string> s_aPendingFactions;

	//------------------------------------------------------------------------------------------------
	//! Faction for this slot, or null if the faction manager has fewer factions
	protected Faction GetSlotFaction()
	{
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!factionManager)
			return null;

		array<Faction> factions = {};
		factionManager.GetFactionsList(factions);
		if (m_iFactionSlot < 0 || m_iFactionSlot >= factions.Count())
			return null;

		return factions[m_iFactionSlot];
	}

	//------------------------------------------------------------------------------------------------
	//! Several slots use the same class
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Use the faction name as the slider label
	override SCR_EditorAttributeUIInfo GetUIInfo()
	{
		Faction faction = GetSlotFaction();
		if (!faction || !m_UIInfo)
			return m_UIInfo;

		if (!m_FactionUIInfo)
		{
			m_FactionUIInfo = new SCR_EditorAttributeUIInfo();
			m_FactionUIInfo.CopyFromEditorAttributeUIInfo(m_UIInfo);

			string name = faction.GetFactionName();
			if (name.IsEmpty())
				name = faction.GetFactionKey();
			m_FactionUIInfo.SetName(name + " (" + faction.GetFactionKey() + ")");
		}

		return m_FactionUIInfo;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsGameMode(item))
			return null;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return null;

		Faction faction = GetSlotFaction();
		if (!faction)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(SDRC_DarcModsAttributeHelper.CountFaction(frame.m_Config.enemyFactions, faction.GetFactionKey()));
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return;

		Faction faction = GetSlotFaction();
		if (!faction)
			return;

		//First slot written: start from the current list and apply all slots together on the next frame
		if (!s_aPendingFactions)
		{
			s_aPendingFactions = {};
			s_aPendingFactions.Copy(frame.m_Config.enemyFactions);
			GetGame().GetCallqueue().CallLater(CommitPendingFactions, 0, false);
		}

		string key = faction.GetFactionKey();
		while (s_aPendingFactions.Contains(key))
		{
			s_aPendingFactions.RemoveItemOrdered(key);
		}

		int weight = Math.ClampInt(Math.Round(var.GetFloat()), 0, 10);
		for (int i = 0; i < weight; i++)
		{
			s_aPendingFactions.Insert(key);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Apply the collected weights. Ordered by faction manager order; keys of factions that are not in the
	//! faction manager (e.g., from a mod that is not loaded) are kept at the end.
	protected static void CommitPendingFactions()
	{
		array<string> pending = s_aPendingFactions;
		s_aPendingFactions = null;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame || !pending)
			return;

		//Missions need at least one enemy faction. Keep the current ones if all weights are 0.
		if (pending.IsEmpty())
		{
			SDRC_Log.Add("[SDRC_EnemyFactionWeightEditorAttribute] All enemy faction weights are 0. Keeping: " + frame.m_Config.enemyFactions, LogLevel.WARNING);
			return;
		}

		array<string> ordered = {};
		FactionManager factionManager = GetGame().GetFactionManager();
		if (factionManager)
		{
			array<Faction> factions = {};
			factionManager.GetFactionsList(factions);
			foreach (Faction faction : factions)
			{
				string key = faction.GetFactionKey();
				int count = SDRC_DarcModsAttributeHelper.CountFaction(pending, key);
				for (int i = 0; i < count; i++)
				{
					ordered.Insert(key);
				}
				while (pending.Contains(key))
				{
					pending.RemoveItemOrdered(key);
				}
			}
		}

		foreach (string otherKey : pending)
		{
			ordered.Insert(otherKey);
		}

		if (SDRC_DarcModsAttributeHelper.IsSameList(ordered, frame.m_Config.enemyFactions))
			return;

		frame.SetEnemyFactions(ordered);
		SDRC_DarcModsAttributeHelper.ScheduleSave();
	}
}

//------------------------------------------------------------------------------------------------
//! Maximum amount of dynamic missions. -1 = calculated from the world size.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_MissionDynamicCountEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsGameMode(item))
			return null;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(frame.m_Config.missionDynamic.count);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return;

		int value = Math.Round(var.GetFloat());
		if (value == frame.m_Config.missionDynamic.count)
			return;

		frame.SetMissionCountDynamic(value);
		SDRC_DarcModsAttributeHelper.ScheduleSave();
	}
}

//------------------------------------------------------------------------------------------------
/*!
Base for delays shown in minutes but stored in seconds.
The slider step (m_baseValues) can be coarser than the stored value, e.g. 20 s = 0.33 min. A value is only
written when the slider was moved by at least half a step, so opening and confirming the settings
does not round the stored value.
*/
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_MinutesEditorAttributeBase : SCR_BaseValueListEditorAttribute
{
	[Attribute("0.5", desc: "Same as m_fStep in m_baseValues. Changes smaller than half of this are ignored.")]
	protected float m_fStepMinutes;

	//------------------------------------------------------------------------------------------------
	//! Override: return the stored delay (seconds)
	protected int GetSeconds(SDRC_MissionFrame frame)
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Override: store the delay (seconds)
	protected void SetSeconds(SDRC_MissionFrame frame, int seconds)
	{
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsGameMode(item))
			return null;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(GetSeconds(frame) / 60.0);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return;

		float minutes = var.GetFloat();
		float currentMinutes = GetSeconds(frame) / 60.0;
		if (Math.AbsFloat(minutes - currentMinutes) < m_fStepMinutes * 0.5)
			return;		//Not moved

		SetSeconds(frame, Math.Round(minutes * 60));
		SDRC_DarcModsAttributeHelper.ScheduleSave();
	}
}

//------------------------------------------------------------------------------------------------
//! Minimum delay between dynamic missions. Shown in minutes, stored in seconds.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_MissionDynamicDelayEditorAttribute : SDRC_MinutesEditorAttributeBase
{
	//------------------------------------------------------------------------------------------------
	override protected int GetSeconds(SDRC_MissionFrame frame)
	{
		return frame.m_Config.missionDynamic.delayBetween;
	}

	//------------------------------------------------------------------------------------------------
	override protected void SetSeconds(SDRC_MissionFrame frame, int seconds)
	{
		//Read on every cycle, so the new value is used immediately
		frame.m_Config.missionDynamic.delayBetween = seconds;
		SDRC_Log.Add("[SDRC_MissionDynamicDelayEditorAttribute] Delay between dynamic missions: " + seconds + " s", LogLevel.NORMAL);
	}
}

//------------------------------------------------------------------------------------------------
//! Maximum amount of static missions. -1 = calculated from the world size.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_MissionStaticCountEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsGameMode(item))
			return null;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(frame.m_Config.missionStatic.count);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		SDRC_MissionFrame frame = SDRC_DarcModsAttributeHelper.GetMissionFrame();
		if (!frame)
			return;

		int value = Math.Round(var.GetFloat());
		if (value == frame.m_Config.missionStatic.count)
			return;

		frame.SetMissionCountStatic(value);
		SDRC_DarcModsAttributeHelper.ScheduleSave();
	}
}

//------------------------------------------------------------------------------------------------
//! Delay between static missions. Shown in minutes, stored in seconds.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class SDRC_MissionStaticDelayEditorAttribute : SDRC_MinutesEditorAttributeBase
{
	//------------------------------------------------------------------------------------------------
	override protected int GetSeconds(SDRC_MissionFrame frame)
	{
		return frame.m_Config.missionStatic.delayBetween;
	}

	//------------------------------------------------------------------------------------------------
	override protected void SetSeconds(SDRC_MissionFrame frame, int seconds)
	{
		//Used as the mission cycle delay while static missions spawn. Never 0, to avoid a cycle on every frame.
		frame.m_Config.missionStatic.delayBetween = Math.Max(1, seconds);
		SDRC_Log.Add("[SDRC_MissionStaticDelayEditorAttribute] Delay between static missions: " + frame.m_Config.missionStatic.delayBetween + " s", LogLevel.NORMAL);
	}
}
