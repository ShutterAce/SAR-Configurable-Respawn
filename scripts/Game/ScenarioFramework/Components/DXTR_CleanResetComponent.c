[ComponentEditorProps(category: "GameScripted/ScenarioFramework/Components", description: "Fully resets an Area, Layer, or Slot to a clean state when CleanReset() is called")]
class DXTR_CleanResetComponentClass : ScriptComponentClass
{
}

class DXTR_CleanResetComponent : ScriptComponent
{
	[Attribute("1.5", UIWidgets.EditBox, desc: "Seconds between the delete pass and the rebuild pass", params: "0.1 inf", category: "Clean Reset")]
	protected float m_fRebuildDelay;

	[Attribute("1", UIWidgets.CheckBox, desc: "Also delete AI bodies. Bodies are tracked while the AI is alive, because dead AI drop out of their group", category: "Clean Reset")]
	protected bool m_bCleanBodies;

	[Attribute("3", UIWidgets.EditBox, desc: "Seconds between snapshots of living AI (only used when Clean Up Bodies is on)", params: "1 inf", category: "Clean Reset")]
	protected float m_fTrackInterval;

	[Attribute("0", UIWidgets.CheckBox, desc: "Print reset events to the log", category: "Clean Reset")]
	protected bool m_bDebugLogging;

	protected SCR_ScenarioFrameworkLayerBase m_Layer;
	protected ref array<EntityID> m_aTracked = {};
	protected ref array<EntityID> m_aTrackedWeapons = {};
	protected bool m_bResetInProgress;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		if (m_bCleanBodies)
			GetGame().GetCallqueue().CallLater(TrackAI, Math.Max(1000, m_fTrackInterval * 1000), true);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FindLayer()
	{
		if (m_Layer)
			return true;

		IEntity owner = GetOwner();
		if (!owner)
			return false;

		m_Layer = SCR_ScenarioFrameworkLayerBase.Cast(owner.FindComponent(SCR_ScenarioFrameworkLayerBase));
		if (!m_Layer)
			PrintFormat("[DXTR_CleanReset] '%1' requires an Area, Layer, or Slot component", owner.GetName(), level: LogLevel.ERROR);

		return m_Layer != null;
	}

	//------------------------------------------------------------------------------------------------
	// Gathers every AI slot under (or at) the owner
	protected void CollectAISlots(notnull array<SCR_ScenarioFrameworkSlotAI> outSlots)
	{
		SCR_ScenarioFrameworkSlotAI direct = SCR_ScenarioFrameworkSlotAI.Cast(m_Layer);
		if (direct)
		{
			outSlots.Insert(direct);
			return;
		}

		array<SCR_ScenarioFrameworkLayerBase> children = {};
		array<SCR_ScenarioFrameworkLayerBase> descendants = {};
		m_Layer.GetChildren(children);

		foreach (SCR_ScenarioFrameworkLayerBase child : children)
		{
			if (!child)
				continue;

			SCR_ScenarioFrameworkSlotAI childAI = SCR_ScenarioFrameworkSlotAI.Cast(child);
			if (childAI)
			{
				outSlots.Insert(childAI);
				continue;
			}

			descendants.Clear();
			child.GetAllLayers(descendants);
			foreach (SCR_ScenarioFrameworkLayerBase desc : descendants)
			{
				SCR_ScenarioFrameworkSlotAI descAI = SCR_ScenarioFrameworkSlotAI.Cast(desc);
				if (descAI)
					outSlots.Insert(descAI);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Records the character of every AI currently in a group. Bodies stay in the list after
	// they leave the group, which is what lets us find them later.
	protected void TrackAI()
	{
		if (m_bResetInProgress || !FindLayer())
			return;

		array<SCR_ScenarioFrameworkSlotAI> slots = {};
		CollectAISlots(slots);

		foreach (SCR_ScenarioFrameworkSlotAI slot : slots)
		{
			if (!slot)
				continue;

			IEntity spawned = slot.GetSpawnedEntity();
			AIGroup group = AIGroup.Cast(spawned);
			if (!group && spawned)
			{
				AIControlComponent control = AIControlComponent.Cast(spawned.FindComponent(AIControlComponent));
				if (control)
				{
					AIAgent soloAgent = control.GetControlAIAgent();
					if (soloAgent)
						group = soloAgent.GetParentGroup();
				}
			}

			if (!group)
				continue;
			
			array<AIAgent> agents = {};
			group.GetAgents(agents);
			foreach (AIAgent agent : agents)
			{
				if (!agent)
					continue;

				IEntity character = agent.GetControlledEntity();
				if (!character)
					continue;

				EntityID id = character.GetID();
				if (m_aTracked.Find(id) == -1)
					m_aTracked.Insert(id);

				// ---- New: track this character's weapons ----
				BaseWeaponManagerComponent wm = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
				if (wm)
				{
					array<IEntity> weapons = {};
					wm.GetWeaponsList(weapons);
					foreach (IEntity weapon : weapons)
					{
						if (!weapon)
							continue;

						EntityID wid = weapon.GetID();
						if (m_aTrackedWeapons.Find(wid) == -1)
							m_aTrackedWeapons.Insert(wid);
					}
				}
				// ---- End new ----
			}
		}
	}
	
	//------------------------------------------------------------------------------------------------
	protected void DeleteTracked()
	{
		BaseWorld world = GetGame().GetWorld();
		int deleted = 0;

		foreach (EntityID id : m_aTracked)
		{
			IEntity entity = world.FindEntityByID(id);
			if (!entity)
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			deleted++;
		}

		foreach (EntityID wid : m_aTrackedWeapons)
		{
			IEntity weapon = world.FindEntityByID(wid);
			if (!weapon)
				continue;

			// Only delete weapons lying loose. If something is holding or storing it, leave it alone.
			if (weapon.GetParent())
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(weapon);
		}

		m_aTrackedWeapons.Clear();
		m_aTracked.Clear();

		if (m_bDebugLogging)
			PrintFormat("[DXTR_CleanReset] deleted %1 tracked character(s)", deleted, level: LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Call from a trigger action or script. Ignored if a reset is already running.
	void CleanReset()
	{
		if (!Replication.IsServer() || m_bResetInProgress || !FindLayer())
			return;

		m_bResetInProgress = true;

		if (m_bDebugLogging)
			PrintFormat("[DXTR_CleanReset] '%1' pass 1: delete previous", GetOwner().GetName(), level: LogLevel.NORMAL);

		// Last snapshot catches anyone who spawned since the previous tick, then wipe the bodies
		if (m_bCleanBodies)
		{
			TrackAI();
			DeleteTracked();
		}

		// Pass 1: restore and delete the previous entities, no reinit
		m_Layer.RestoreToDefault(true, false, true, true);

		GetGame().GetCallqueue().CallLater(RebuildPass, Math.Max(100, m_fRebuildDelay * 1000), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void RebuildPass()
	{
		if (m_bDebugLogging)
			PrintFormat("[DXTR_CleanReset] '%1' pass 2: reinit", GetOwner().GetName(), level: LogLevel.NORMAL);

		// Pass 2: restore with reinit, no delete
		if (m_Layer)
			m_Layer.RestoreToDefault(true, true, true, false);

		m_bResetInProgress = false;
	}

	//------------------------------------------------------------------------------------------------
	void ~DXTR_CleanResetComponent()
	{
		ArmaReforgerScripted game = GetGame();
		if (!game)
			return;

		ScriptCallQueue queue = game.GetCallqueue();
		if (!queue)
			return;

		queue.Remove(TrackAI);
		queue.Remove(RebuildPass);
	}
}