[BaseContainerProps(), SCR_ContainerActionTitle()]
class DXTR_ActionCleanReset : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Name of the Area/Layer/Slot entity that has the DXTR_CleanResetComponent")]
	protected string m_sTargetName;

	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		IEntity target = GetGame().GetWorld().FindEntityByName(m_sTargetName);
		if (!target)
			return;

		DXTR_CleanResetComponent comp = DXTR_CleanResetComponent.Cast(target.FindComponent(DXTR_CleanResetComponent));
		if (comp)
			comp.CleanReset();
	}
}