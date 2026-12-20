//SDRC_MapMissionStatsUI.c

//------------------------------------------------------------------------------------------------
/*!
GM view of the mission stats (SDRC_MissionStats) in the map. Adds a button to the map tool menu,
the same way as the vanilla task list (SCR_MapTaskListUI). The button is shown only for players with
full Game Master rights.

The panel has two tabs:
- Active: missions that are starting or running (INIT, SPAWN, ACTIVE, END)
- Completed: missions that have ended (EXIT, FAILED) with the result

The stats are asked from the server (SDRC_RplPlayerComp_MissionStats) when the panel is opened and
refreshed while it is open.

NOTE: Added to the map with Configs/Map/MapFullscreen.conf and Configs/Map/MapFullscreenCoop.conf
*/

//------------------------------------------------------------------------------------------------
enum SDRC_EMissionStatsTab
{
	ACTIVE,
	COMPLETED
}

//------------------------------------------------------------------------------------------------
class SDRC_MapMissionStatsUI : SCR_MapUIBaseComponent
{
	[Attribute("{6B3C10A1E2F40001}UI/layouts/Map/SDRC_MissionStats.layout", UIWidgets.ResourceNamePicker, "Panel layout", "layout")]
	protected ResourceName m_sPanelLayout;

	[Attribute("{6B3C10A1E2F40002}UI/layouts/Map/SDRC_MissionStatsRow.layout", UIWidgets.ResourceNamePicker, "Row layout", "layout")]
	protected ResourceName m_sRowLayout;

	[Attribute("{A5326D834EB28E28}UI/layouts/Task/TaskListTabEntry.layout", UIWidgets.ResourceNamePicker, "Tab layout (vanilla task list tab)", "layout")]
	protected ResourceName m_sTabLayout;

	[Attribute("listView", desc: "Tool menu icon from the vanilla tool menu imageset")]
	protected string m_sToolMenuIconName;

	[Attribute("110", desc: "Tool menu sort priority. Lower value is higher in the menu.")]
	protected int m_iToolMenuPriority;

	[Attribute("5", desc: "Refresh interval while the panel is open (seconds)", params: "1 60")]
	protected int m_iRefreshInterval;

	protected const int ROWS_PER_PAGE = 15;			//Missions shown at a time. Use the < > buttons for more.
	protected const float PANEL_WIDTH = 420;
	protected const float PANEL_HEIGHT = 450;		//Tabs (40) + summary (30) + 15 rows of 24 (360) + bottom padding. Fixed, see SDRC_MissionStats.layout.
	protected const float PANEL_GAP = 4;

	protected SCR_MapToolMenuUI m_ToolMenu;
	protected SCR_MapToolEntry m_ToolMenuEntry;
	protected SCR_EditorManagerEntity m_EditorManager;

	protected Widget m_wPanel;
	protected Widget m_wTabs;
	protected Widget m_wList;
	protected Widget m_wPrevButton;
	protected Widget m_wNextButton;
	protected TextWidget m_wSummary;
	protected ref array<Widget> m_aTabWidgets = {};

	protected SDRC_EMissionStatsTab m_eTab = SDRC_EMissionStatsTab.ACTIVE;
	protected bool m_bOpened;
	protected int m_iFirstRow;				//Index of the first shown mission in the selected tab (paging)

	//------------------------------------------------------------------------------------------------
	override void Init()
	{
		m_ToolMenu = SCR_MapToolMenuUI.Cast(m_MapEntity.GetMapUIComponent(SCR_MapToolMenuUI));
		if (!m_ToolMenu)
			return;

		m_ToolMenuEntry = m_ToolMenu.RegisterToolMenuEntry(SCR_MapToolMenuUI.s_sToolMenuIcons, m_sToolMenuIconName, m_iToolMenuPriority, m_bIsExclusive);
		m_ToolMenuEntry.m_OnClick.Insert(OnToolMenuClicked);
		m_ToolMenuEntry.GetOnDisableMapUIInvoker().Insert(OnDisableMapUI);
		m_ToolMenuEntry.SetEnabled(true);
		m_ToolMenuEntry.SetVisible(IsGM());
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnMapOpen(MapConfiguration config)
	{
		super.OnMapOpen(config);

		//GM rights can be given or removed during the game
		m_EditorManager = SCR_EditorManagerEntity.GetInstance();
		if (m_EditorManager)
			m_EditorManager.GetOnLimitedChange().Insert(OnEditorLimitedChange);

		if (m_ToolMenuEntry)
			m_ToolMenuEntry.SetVisible(IsGM());

		SDRC_RplPlayerComp playerComp = SDRC_RplPlayerComp.FindLocalInstance();
		if (playerComp)
			playerComp.GetOnMissionStatsReceived().Insert(OnMissionStatsReceived);

		CreatePanel();
		SetOpen(false);		//Always closed when the map opens. Opened from the tool menu.
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnMapClose(MapConfiguration config)
	{
		SetOpen(false);

		if (m_EditorManager)
			m_EditorManager.GetOnLimitedChange().Remove(OnEditorLimitedChange);
		m_EditorManager = null;

		SDRC_RplPlayerComp playerComp = SDRC_RplPlayerComp.FindLocalInstance();
		if (playerComp)
			playerComp.GetOnMissionStatsReceived().Remove(OnMissionStatsReceived);

		if (m_wPanel)
			m_wPanel.RemoveFromHierarchy();
		m_wPanel = null;
		m_wTabs = null;
		m_wList = null;
		m_wPrevButton = null;
		m_wNextButton = null;
		m_wSummary = null;
		m_aTabWidgets.Clear();

		super.OnMapClose(config);
	}

	//------------------------------------------------------------------------------------------------
	//! True if the local player has full Game Master rights
	protected bool IsGM()
	{
		SCR_EditorManagerEntity editorManager = SCR_EditorManagerEntity.GetInstance();
		if (!editorManager)
			return false;

		return !editorManager.IsLimited();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEditorLimitedChange(bool isLimited)
	{
		if (m_ToolMenuEntry)
			m_ToolMenuEntry.SetVisible(!isLimited);

		if (isLimited)
			SetOpen(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void CreatePanel()
	{
		if (m_wPanel)
			return;

		//Same widget tree as the tool menu, so the panel is drawn on the same level and positions match
		Widget parent = m_MapEntity.GetMapMenuRoot();
		if (!parent)
			parent = m_RootWidget;
		if (!parent)
			return;

		m_wPanel = GetGame().GetWorkspace().CreateWidgets(m_sPanelLayout, parent);
		if (!m_wPanel)
		{
			SDRC_Log.Add("[SDRC_MapMissionStatsUI:CreatePanel] Could not create the panel: " + m_sPanelLayout, LogLevel.ERROR);
			return;
		}

		m_wTabs = m_wPanel.FindAnyWidget("Tabs");
		m_wList = m_wPanel.FindAnyWidget("List");
		m_wSummary = TextWidget.Cast(m_wPanel.FindAnyWidget("Summary"));

		CreateTab(SDRC_EMissionStatsTab.ACTIVE, "Active");
		CreateTab(SDRC_EMissionStatsTab.COMPLETED, "Completed");
		UpdateTabColors();

		m_wPrevButton = CreatePageButton("<");
		m_wNextButton = CreatePageButton(">");

		m_wPanel.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Tab button from the vanilla task list tab layout. The index in m_aTabWidgets is the tab enum value.
	protected void CreateTab(SDRC_EMissionStatsTab tab, string text)
	{
		if (!m_wTabs)
			return;

		Widget tabWidget = GetGame().GetWorkspace().CreateWidgets(m_sTabLayout, m_wTabs);
		if (!tabWidget)
			return;

		TextWidget textWidget = TextWidget.Cast(tabWidget.FindAnyWidget("m_wText"));
		if (textWidget)
			textWidget.SetText(text);

		SCR_ScriptedWidgetComponent comp = SCR_ScriptedWidgetComponent.Cast(tabWidget.FindHandler(SCR_TaskListTabEntryUIComponent));
		if (comp)
			comp.m_OnClick.Insert(OnTabClicked);

		m_aTabWidgets.Insert(tabWidget);
	}

	//------------------------------------------------------------------------------------------------
	//! Page button (< or >), same look as the tabs
	protected Widget CreatePageButton(string text)
	{
		if (!m_wTabs)
			return null;

		Widget button = GetGame().GetWorkspace().CreateWidgets(m_sTabLayout, m_wTabs);
		if (!button)
			return null;

		TextWidget textWidget = TextWidget.Cast(button.FindAnyWidget("m_wText"));
		if (textWidget)
			textWidget.SetText(text);

		Widget background = button.FindAnyWidget("m_wBackground");
		if (background)
			background.SetColor(GUIColors.DEFAULT_GLOW);

		SCR_ScriptedWidgetComponent comp = SCR_ScriptedWidgetComponent.Cast(button.FindHandler(SCR_TaskListTabEntryUIComponent));
		if (comp)
			comp.m_OnClick.Insert(OnPageClicked);

		return button;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPageClicked(SCR_ScriptedWidgetComponent comp)
	{
		if (!comp)
			return;

		if (comp.GetRootWidget() == m_wPrevButton)
			m_iFirstRow -= ROWS_PER_PAGE;
		else
			m_iFirstRow += ROWS_PER_PAGE;

		RefreshList();		//Clamps m_iFirstRow
	}

	//------------------------------------------------------------------------------------------------
	protected void OnTabClicked(SCR_ScriptedWidgetComponent comp)
	{
		if (!comp)
			return;

		int idx = m_aTabWidgets.Find(comp.GetRootWidget());
		if (idx < 0 || idx == m_eTab)
			return;

		m_eTab = idx;
		m_iFirstRow = 0;
		UpdateTabColors();
		RefreshList();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateTabColors()
	{
		foreach (int idx, Widget tabWidget : m_aTabWidgets)
		{
			Widget background = tabWidget.FindAnyWidget("m_wBackground");
			if (!background)
				continue;

			if (idx == m_eTab)
				background.SetColor(UIColors.CONTRAST_COLOR);
			else
				background.SetColor(GUIColors.DEFAULT_GLOW);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnToolMenuClicked(SCR_ButtonBaseComponent comp)
	{
		SetOpen(!m_bOpened);
	}

	//------------------------------------------------------------------------------------------------
	//! Another exclusive map tool was opened
	protected void OnDisableMapUI()
	{
		SetOpen(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetOpen(bool open)
	{
		m_bOpened = open;

		if (m_ToolMenuEntry)
			m_ToolMenuEntry.SetActive(open);

		GetGame().GetCallqueue().Remove(RequestStats);

		if (!m_wPanel)
			return;

		m_wPanel.SetVisible(open);
		if (!open)
			return;

		UpdatePanelPosition();
		RefreshList();
		RequestStats();
		GetGame().GetCallqueue().CallLater(RequestStats, m_iRefreshInterval * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Place the panel right of the tool menu, top aligned with it. The size is fixed (15 missions).
	protected void UpdatePanelPosition()
	{
		if (!m_wPanel || !m_ToolMenu)
			return;

		FrameSlot.SetSize(m_wPanel, PANEL_WIDTH, PANEL_HEIGHT);

		Widget toolMenuBackground = m_ToolMenu.GetBackgroundWidget();
		if (!toolMenuBackground)
			return;

		toolMenuBackground.Update();

		float x, y, w, h;
		toolMenuBackground.GetScreenPos(x, y);
		toolMenuBackground.GetScreenSize(w, h);

		//Panel position is relative to its parent widget
		float parentX, parentY;
		Widget parent = m_wPanel.GetParent();
		if (parent)
			parent.GetScreenPos(parentX, parentY);

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float posX = workspace.DPIUnscale(x + w - parentX) + PANEL_GAP;
		float posY = workspace.DPIUnscale(y - parentY);

		FrameSlot.SetPos(m_wPanel, posX, posY);
	}

	//------------------------------------------------------------------------------------------------
	protected void RequestStats()
	{
		SDRC_RplPlayerComp playerComp = SDRC_RplPlayerComp.FindLocalInstance();
		if (playerComp)
			playerComp.RequestMissionStats();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMissionStatsReceived()
	{
		if (m_bOpened)
			RefreshList();
	}

	//------------------------------------------------------------------------------------------------
	//! Rebuild the list for the selected tab. Newest missions first, ROWS_PER_PAGE at a time.
	protected void RefreshList()
	{
		if (!m_wList)
			return;

		SCR_WidgetHelper.RemoveAllChildren(m_wList);

		array<ref SDRC_MissionStatView> stats;
		SDRC_RplPlayerComp playerComp = SDRC_RplPlayerComp.FindLocalInstance();
		if (playerComp)
		{
			stats = playerComp.GetMissionStats();
		}

		if (!stats)
		{
			stats = {};
		}

		//Counts and the missions of the selected tab, newest first
		array<SDRC_MissionStatView> tabStats = {};
		int activeCount, completedCount, winCount, loseCount;
		for (int i = stats.Count() - 1; i >= 0; i--)
		{
			SDRC_MissionStatView stat = stats[i];
			bool isActive = IsActiveState(stat.state);

			if (isActive)
			{
				activeCount++;
			}
			else
			{
				completedCount++;
				if (stat.success == SDRC_EMissionSuccess.WIN)
					winCount++;
				if (stat.success == SDRC_EMissionSuccess.LOSE)
					loseCount++;
			}

			if (isActive == (m_eTab == SDRC_EMissionStatsTab.ACTIVE))
				tabStats.Insert(stat);
		}

		//Page
		int total = tabStats.Count();
		int lastPageFirst = 0;
		if (total > 0)
		{
			lastPageFirst = ((total - 1) / ROWS_PER_PAGE) * ROWS_PER_PAGE;
		}
			
		m_iFirstRow = Math.ClampInt(m_iFirstRow, 0, lastPageFirst);
		int lastRow = m_iFirstRow + ROWS_PER_PAGE;
		if (lastRow > total)
		{
			lastRow = total;
		}

		for (int row = m_iFirstRow; row < lastRow; row++)
		{
			AddRow(tabStats[row]);
		}

		if (m_wPrevButton)
		{
			m_wPrevButton.SetOpacity(BoolToOpacity(m_iFirstRow > 0));
		}
		
		if (m_wNextButton)
		{
			m_wNextButton.SetOpacity(BoolToOpacity(lastRow < total));
		}

		if (m_wSummary)
		{
			string pageText = "0 / 0";
			if (total > 0)
				pageText = (m_iFirstRow + 1).ToString() + "-" + lastRow + " / " + total;

			m_wSummary.SetText("Active " + activeCount + "  |  Completed " + completedCount + "  |  Won " + winCount + "  |  Lost " + loseCount + "  |  " + pageText);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Page buttons are dimmed when there is nothing to show in that direction
	protected float BoolToOpacity(bool enabled)
	{
		if (enabled)
			return 1;

		return 0.3;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsActiveState(SDRC_EMissionState state)
	{
		return state == SDRC_EMissionState.INIT || state == SDRC_EMissionState.SPAWN || state == SDRC_EMissionState.ACTIVE || state == SDRC_EMissionState.END;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddRow(SDRC_MissionStatView stat)
	{
		Widget row = GetGame().GetWorkspace().CreateWidgets(m_sRowLayout, m_wList);
		if (!row)
			return;

		SetRowText(row, "Id", stat.id, Color.WHITE);
		SetRowText(row, "Type", SCR_Enum.GetEnumName(SDRC_EMissionType, stat.type), Color.WHITE);

		if (m_eTab == SDRC_EMissionStatsTab.ACTIVE)
		{
			SetRowText(row, "Status", SCR_Enum.GetEnumName(SDRC_EMissionState, stat.state), Color.WHITE);
			return;
		}

		//Completed: show the result
		if (stat.state == SDRC_EMissionState.FAILED)
		{
			SetRowText(row, "Status", "FAILED TO START", Color.GRAY);
			return;
		}

		int color = Color.WHITE;
		switch (stat.success)
		{
			case SDRC_EMissionSuccess.WIN:		color = Color.GREEN; break;
			case SDRC_EMissionSuccess.LOSE:		color = Color.RED; break;
			case SDRC_EMissionSuccess.DELETED:	color = Color.GRAY; break;
		}
		SetRowText(row, "Status", SCR_Enum.GetEnumName(SDRC_EMissionSuccess, stat.success), color);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetRowText(Widget row, string name, string text, int color)
	{
		TextWidget textWidget = TextWidget.Cast(row.FindAnyWidget(name));
		if (!textWidget)
			return;

		textWidget.SetText(text);
		textWidget.SetColor(Color.FromInt(color));
	}
}
