//Helpers SDRC_DebugHelper.c

//------------------------------------------------------------------------------------------------
/*!
The entity that takes care of showing debug markers and other things. Currently works only in WB.
*/

//------------------------------------------------------------------------------------------------
modded enum SCR_DebugMenuID {
	#ifndef SDRC_RELEASE
	    MODMENU = 244,
	#endif
	#ifdef SDRC_RELEASE
		MODMENU,
	#endif
    MODMENU_WAYPOINTS,
    MODMENU_MARKS,
	MODMENU_SPHERES,
	MODMENU_LINES,
	MODMENU_INFO,
}

//------------------------------------------------------------------------------------------------
class SDRC_DebugHelperPos : Managed
{
	vector pos;
	int color;
	float radius;
	float height;
	string id;
}

//------------------------------------------------------------------------------------------------
class SDRC_DebugHelperLine : Managed
{
	ref array<vector> pos = {};
	vector direction;
	int color;
	string id;
}

//------------------------------------------------------------------------------------------------
sealed class SDRC_DebugHelper
{
	static bool m_DebugSlots = true;	//TBD: Slots functionality is very untested. Should be under MODMENU
	#ifdef WORKBENCH
		static ref array<ref SDRC_DebugHelperPos> m_Pos = {};
		static ref array<ref SDRC_DebugHelperPos> m_Sphere = {};
		static ref array<ref SDRC_DebugHelperLine> m_Line = {};
		static ref array<IEntity> m_Slots = {};
//		static ref array<ref SDRC_DebugHelperPos> m_MapCircle = {};
	#endif
	
	//------------------------------------------------------------------------------------------------
	static void ~SDRC_DebugHelper()
	{
		Clear();
	}
	
	//------------------------------------------------------------------------------------------------
	/*!
	Setup the SDRC_DebugHelper. Can be used to run some default code in start.
	*/
	static void Setup()
	{		
		#ifdef WORKBENCH
			#ifndef DEBUG_DO_NOT_CLEAR
				Clear();
			#endif
			
			// Some init script
			const string categoryName = "DarcDebug";
			DiagMenu.RegisterMenu(SCR_DebugMenuID.MODMENU , categoryName, categoryName);
			{
			    DiagMenu.RegisterBool(SCR_DebugMenuID.MODMENU_WAYPOINTS, "", "Show waypoints", categoryName);
			    DiagMenu.RegisterBool(SCR_DebugMenuID.MODMENU_MARKS, "", "Show markers", categoryName);
			    DiagMenu.RegisterBool(SCR_DebugMenuID.MODMENU_SPHERES, "", "Show spheres", categoryName);
			    DiagMenu.RegisterBool(SCR_DebugMenuID.MODMENU_LINES, "", "Show lines", categoryName);
			    DiagMenu.RegisterBool(SCR_DebugMenuID.MODMENU_INFO, "", "Show info", categoryName);
			}
		#endif
	}		

	//------------------------------------------------------------------------------------------------
	/*!
	Clear all markers
	*/
	static void Clear()
	{
		#ifdef WORKBENCH
			m_Pos.Clear();
			m_Sphere.Clear();
			m_Line.Clear();
			m_Slots.Clear();
		#endif
	}
	
	//------------------------------------------------------------------------------------------------
	/*!
	Configure SDRC_DebugHelper.
	*/
	static void Configure(bool waypoint, bool marks, bool spheres, bool lines = true, bool info = true)
	{
		DiagMenu.SetValue(SCR_DebugMenuID.MODMENU_WAYPOINTS, waypoint);
		DiagMenu.SetValue(SCR_DebugMenuID.MODMENU_MARKS, marks);
		DiagMenu.SetValue(SCR_DebugMenuID.MODMENU_SPHERES, marks);
		DiagMenu.SetValue(SCR_DebugMenuID.MODMENU_LINES, lines);
		DiagMenu.SetValue(SCR_DebugMenuID.MODMENU_INFO, info);
	}		
		
	//------------------------------------------------------------------------------------------------
	/*!
	Call this on EOnFrame
	*/
	static void OnFrame(IEntity owner)
	{	
		#ifdef WORKBENCH
			if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_WAYPOINTS))
			{
				SDRC_DebugHelper.DrawWaypointShapes();
				SDRC_DebugHelper.DrawWaypointLines();
			}
			
			if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_MARKS))
			{		
				SDRC_DebugHelper.DrawMarks();
			}
			
			if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_SPHERES))
			{		
				SDRC_DebugHelper.DrawSpheres();
			}
			
			if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_LINES))
			{		
				SDRC_DebugHelper.DrawLines();
			}
			
			if (m_DebugSlots)
			{			
				SDRC_DebugHelper.DrawSlots();	
			}
		#endif
	}
	
	//------------------------------------------------------------------------------------------------
	/*!
	Draws lines between the waypoints the AI group has.
	\param 
	*/
	static void DrawLines()
	{
		#ifdef WORKBENCH	
			const int pLimit = 4;
			int shapeFlags = ShapeFlags.ONCE;
			int color = Color.RED;
			
			vector p[pLimit];
	
			foreach (SDRC_DebugHelperLine line : m_Line)
			{			
				p[0] = line.pos[0];
				p[1] = line.pos[1];
				
				Shape.CreateLines(line.color, shapeFlags, p, 2);
			}
		#endif
	}		
	
	//------------------------------------------------------------------------------------------------
	/*!
	Draws lines between the waypoints the AI group has.
	\param 
	*/
	static void DrawWaypointLines()
	{
		#ifdef WORKBENCH			
			const int pLimit = 50;
			array<AIGroup> groups = {};
			array<AIWaypoint> waypoints = {};
			array<AIWaypoint> waypointsCycle = {};	
			int shapeFlags = ShapeFlags.ONCE;
			int color;
			bool isCycle;
			
			vector p[pLimit];
	
			SDRC_AIHelper.GroupFindAll(groups);
			
			foreach (AIGroup group : groups)
			{
				if (group != null)
				{
					int index = 0;
					isCycle = false;		//Per group
					color = Color.RED;		//Per group
					
					group.GetWaypoints(waypoints);
					
					//If group has no waypoints, check the next group
					if (waypoints.Count() == 0)
					{
						continue;
					}
	
					//Find if it is a cycle				
					foreach (AIWaypoint wp : waypoints)
					{
						if (AIWaypointCycle.Cast(wp) != null)
						{
							isCycle = true;
							break;
						}
					}
					
					//Put the current group position as the first one
					p[index] = RaiseWaypointPos(group.GetOrigin());
					index++;				
					
					//If it is a cycle, make a line to the next target waypoint
					if (isCycle)
					{
						p[index] = RaiseWaypointPos(waypoints[0]);
						index++;
						Shape.CreateLines(color, shapeFlags, p, index);		//2 points: group -> first waypoint
						//Reset the index to draw the cycle properly
						index = 0;										
					}
						
					foreach (AIWaypoint wp : waypoints)
					{				
						if (AIWaypointCycle.Cast(wp) == null && !isCycle)	//Filter cycle waypoints away
						{
							vector pos = RaiseWaypointPos(wp);
							p[index] = pos;
							index++;
						}
						
						if (AIWaypointCycle.Cast(wp) != null && isCycle)
						{
							AIWaypointCycle.Cast(wp).GetWaypoints(waypointsCycle);
							foreach (AIWaypoint wpc : waypointsCycle)
							{
								if (index >= (pLimit - 1))	//-1 to have a slot for closing the cycle
									break;
								
								vector pos = RaiseWaypointPos(wpc);
								p[index] = pos;
								index++;
							}						
						}
						
						if (index >= (pLimit - 1))	//-1 to have a slot for cycle wp
						{
							SDRC_Log.Add("[SDRC_DebugHelper:DrawWaypointLines] There are more than " + pLimit + " waypoints. Ignoring the rest.", LogLevel.WARNING);						
							break;
						}
					}
					
					if (isCycle)
					{
						p[index] = p[0];		//Close the cycle
						index++;	
						color = Color.BLUE;		//Cycle is blue
					}
					
					//A line needs at least two points. E.g., an empty cycle waypoint gives only one.
					if (index > 1)
					{
						Shape.CreateLines(color, shapeFlags, p, index);
					}
				}
			}
		#endif		
	}	
				
	//------------------------------------------------------------------------------------------------
	static void DrawWaypointShapes()
	{
		#ifdef WORKBENCH			
			array<AIGroup> groups = {};		
			array<AIWaypoint> waypoints = {};
			int shapeFlags = ShapeFlags.ONCE;
	
			SDRC_AIHelper.GroupFindAll(groups);	
			
			if (groups.Count() == 0)
				return;
	
			foreach (AIGroup group : groups)
			{
				if (group != null)
				{
					group.GetWaypoints(waypoints);
					foreach (AIWaypoint wp : waypoints)
					{
						vector pos = RaiseWaypointPos(wp);
						Shape.CreateSphere(Color.DARK_RED, shapeFlags, pos, 0.3);
					}
				}
			}
		#endif
	}

	//------------------------------------------------------------------------------------------------
	static void DrawSpheres()
	{
		#ifdef WORKBENCH			
			array<vector> sphere = {};
			int shapeFlags = ShapeFlags.ONCE;
	
			foreach (SDRC_DebugHelperPos dpos: m_Sphere)
			{
				if (dpos != null)
				{
					Shape.CreateSphere(dpos.color, shapeFlags, dpos.pos, dpos.radius);
				}
			}		
		#endif
	}	
	
	//------------------------------------------------------------------------------------------------
	static void DrawMarks()
	{
		#ifdef WORKBENCH			
			int shapeFlags = ShapeFlags.TRANSP|ShapeFlags.ONCE|ShapeFlags.ADDITIVE;
	
			if (m_Pos.Count() == 0)
				return;
			
			foreach (SDRC_DebugHelperPos dpos: m_Pos)
			{
				if (dpos != null)
				{
					Shape.CreateCylinder(dpos.color, shapeFlags, dpos.pos, dpos.radius, dpos.height);
				}
			}			
		#endif
	}	

	//------------------------------------------------------------------------------------------------
	/*!
	Adds cylinder marker on the map for easier finding. Can be either MapItem, IEntity or direct position.
	\param MapItem, IEntity, pos Location of the marker
	\param color Color of the marker
	\param radius
	\param id
	\param height 
	\param snap If the cylinder it so snap to the ground
	*/	
	
	static void AddDebugPosMapItem(MapItem mapItem, int color = Color.RED, float radius = 1.0, string id = "NONE", int height = 300, bool snap = true)
	{
		AddDebugPos(mapItem.GetPos(), color, radius, id, height, snap);
	}

	static void AddDebugPosEntity(IEntity entity, int color = Color.RED, float radius = 1.0, string id = "NONE", int height = 300, bool snap = true)
	{
		AddDebugPos(entity.GetOrigin(), color, radius, id, height, snap);
	}
	
	static void AddDebugPos(vector pos, int color = Color.RED, float radius = 1.0, string id = "NONE", int height = 300, bool snap = true)
	{
		#ifdef WORKBENCH			
			if (SDRC_Conf.SHOW_DEBUG)
			{
				if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_MARKS))
				{
					SDRC_DebugHelperPos dpos = new SDRC_DebugHelperPos;
					if (snap)
					{
						pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + (height/2);
					}
					dpos.pos = pos;
					dpos.color = color;
					dpos.radius = radius;
					dpos.id = id;
					dpos.height = height;
					m_Pos.Insert(dpos);
				}
			}
		#endif		
	}				
	
	//------------------------------------------------------------------------------------------------
	/*!
	Adds sphere on the map for debugging. Can be either MapItem, IEntity or direct position.
	\param MapItem, IEntity, pos Location of the marker
	\param color Color of the marker
	*/	
	
	static void AddDebugSphere(MapItem mapItem, int color = Color.BLUE, float radius = 1.0, string id = "NONE")
	{
		AddDebugSphere(mapItem.GetPos(), color, radius, id);
	}

	static void AddDebugSphere(IEntity entity, int color = Color.BLUE, float radius = 1.0, string id = "NONE")
	{
		AddDebugSphere(entity.GetOrigin(), color, radius, id);
	}
	
	static void AddDebugSphere(vector pos, int color = Color.BLUE, float radius = 1.0, string id = "NONE")
	{
		#ifdef WORKBENCH			
			if (SDRC_Conf.SHOW_DEBUG)
			{
				if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_SPHERES))
				{
					SDRC_DebugHelperPos dpos = new SDRC_DebugHelperPos;
					dpos.pos = pos;
					dpos.color = color;
					dpos.radius = radius;
					dpos.id = id;
					dpos.height = 0;
					m_Sphere.Insert(dpos);
				}
			}
		#endif
	}					

	//------------------------------------------------------------------------------------------------
	static void AddDebugLine(vector pos0, vector pos1, int color = Color.BLUE, string id = "NONE")
	{
		#ifdef WORKBENCH			
			if (SDRC_Conf.SHOW_DEBUG)
			{
				if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_LINES))
				{
					SDRC_DebugHelperLine dpos = new SDRC_DebugHelperLine;
					dpos.pos.Insert(pos0);
					dpos.pos.Insert(pos1);
					dpos.color = color;
					dpos.id = id;
					m_Line.Insert(dpos);
				}
			}
		#endif
	}					
		
	//------------------------------------------------------------------------------------------------
	/*!
	Draw a list of points with connecting lines
	*/	
	static void DrawPointList(array<vector> points, string id = "", int color = ARGB(10, 128, 64, 64), float size = 0.5)
	{
		#ifdef WORKBENCH			
			if (SDRC_Conf.SHOW_DEBUG)
			{
				foreach (int i, vector pos : points)
				{
					SDRC_DebugHelper.AddDebugSphere(pos, color, size, id);			//Red
					
					if (i < (points.Count() - 1))
					{
						SDRC_DebugHelper.AddDebugLine(points[i], points[i+1], color, id);				
					}			
				}
			}
		#endif		
	}	
	
	//------------------------------------------------------------------------------------------------
/*	static void AddMapCircle(vector pos, float radius = 100, int color = Color.BLUE, string id = "NONE")
	{
//		if (DiagMenu.GetBool(SCR_DebugMenuID.MODMENU_SPHERES))	//TBD: Need to add MODMENU_CIRCLE or similar
		{
			SDRC_DebugHelperPos dpos = new SDRC_DebugHelperPos;
			dpos.pos = pos;
			dpos.color = color;
			dpos.radius = radius;
			dpos.id = id;
			dpos.height = 0;
			m_MapCircle.Insert(dpos);
		}
	}					*/

	//------------------------------------------------------------------------------------------------
	/*!
	Deletes a debug cylinder with a certain id. The id works as a wild card.
	*/
	static void DeleteDebugPos(string id)
	{
		#ifdef WORKBENCH			
			for (int i = 0; i < m_Pos.Count(); i++)		
			{
				if (m_Pos[i].id.Contains(id))
				{
					m_Pos.Remove(i);
					i--;
				}			
			}		
		#endif
	}

	//------------------------------------------------------------------------------------------------
	/*!
	Deletes a debug sphere with a certain id. The id works as a wild card.
	*/
	static void DeleteDebugSphere(string id)
	{
		#ifdef WORKBENCH			
			for (int i = 0; i < m_Sphere.Count(); i++)		
			{
				if (m_Sphere[i].id.Contains(id))
				{
					m_Sphere.Remove(i);
					i--;
				}			
			}		
		#endif
	}	
		
	//------------------------------------------------------------------------------------------------
	/*!
	Deletes all debug items with a certain id. The id works as a wild card.
	*/
	static void DeleteDebugItems(string id, bool marks = true, bool spheres = true, bool lines = true)
	{
		#ifdef WORKBENCH			
			if (marks)
			{
				DeleteDebugPos(id);
			}
			
			if (spheres)
			{				
				for (int i = 0; i < m_Sphere.Count(); i++)		
				{
					if (m_Sphere[i].id.Contains(id))
					{
						m_Sphere.Remove(i);
						i--;
					}			
				}
			}
			
			if (lines)
			{
				for (int i = 0; i < m_Line.Count(); i++)		
				{
					if (m_Line[i].id.Contains(id))
					{
						m_Line.Remove(i);
						i--;
					}			
				}
			}
	
	/*		for (i = 0; i < m_Slots.Count(); i++)		
			{
				if (m_Slots[i].id.Contains(id))
				{
					m_Slots.Remove(i);
					i--;
				}			
			}*/
		#endif
	}	

	//------------------------------------------------------------------------------------------------
	/*!
	Move a debug cylinder with a certain id to a new position
	*/
	static void MoveDebugPos(string id, vector pos)
	{
		#ifdef WORKBENCH			
			for (int i = 0; i < m_Pos.Count(); i++)		
			{
				if (m_Pos[i].id == id)
				{
					m_Pos[i].pos = pos;
					break;
				}			
			}		
		#endif		
	}
			
	//------------------------------------------------------------------------------------------------
	static void DrawSlots()
	{
		#ifdef WORKBENCH			
			int shapeFlags = ShapeFlags.ONCE;
	
			if (m_Slots.Count() == 0)
				return;
	
			foreach (IEntity loc: m_Slots)
			{
				if (loc != null)
				{
					vector pos = RaiseWaypointPos(loc.GetOrigin());
					int color = Color.BLUE;
					Shape.CreateCylinder(color, shapeFlags, pos, 1, 100);
				}
			}
		#endif
	}	

	//------------------------------------------------------------------------------------------------
	/*!
	Takes the waypoint/position and raises it with 12 meters.
	\param waypoint Waypoint or position to raise
	*/
	static vector RaiseWaypointPos(AIWaypoint waypoint)
	{
		vector pos = waypoint.GetOrigin();
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 12;
		
		return pos;
	}	

	static vector RaiseWaypointPos(vector pos)
	{
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 12;
		
		return pos;
	}	
}