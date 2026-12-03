class EditorViewportInput extends Input
	transient
	config(Input)
	native;

var EditorEngine	Editor;

cpptext
{
	virtual UBOOL Exec(const TCHAR* Cmd,FOutputDevice& Ar);
}

defaultproperties
{
	Bindings.Add((Name=SpaceBar,Command="MODE WIDGETMODECYCLE"))
	Bindings.Add((Name=Tilde,Command="MODE WIDGETCOORDSYSTEMCYCLE"))
	Bindings.Add((Name=Delete,Command="DELETE"))
	Bindings.Add((Name=F4,Command="EDCALLBACK ACTORPROPS"))
	Bindings.Add((Name=F4,Command="QUIT_EDITOR",Alt=True))
	Bindings.Add((Name=F5,Command="EDCALLBACK SURFPROPS"))
	Bindings.Add((Name=F6,Command="EDCALLBACK LEVELPROPS"))
	Bindings.Add((Name=A,Command="ACTOR SELECT ALL",Shift=True))
	Bindings.Add((Name=B,Command="POLY SELECT MATCHING BRUSH",Shift=True))
	Bindings.Add((Name=C,Command="POLY SELECT ADJACENT COPLANARS",Shift=True))
	Bindings.Add((Name=D,Command="DUPLICATE",Shift=True))
	Bindings.Add((Name=E,Command="ACTOR SELECT MATCHINGSTATICMESH",Shift=True))
	Bindings.Add((Name=F,Command="POLY SELECT ADJACENT FLOORS",Shift=True))
	Bindings.Add((Name=F,Command="EDCALLBACK FITTEXTURETOSURFACE",Control=True,Shift=True))
	Bindings.Add((Name=G,Command="POLY SELECT MATCHING GROUPS",Shift=True))
	Bindings.Add((Name=I,Command="POLY SELECT MATCHING ITEMS",Shift=True))
	Bindings.Add((Name=J,Command="POLY SELECT ADJACENT ALL",Shift=True))
	Bindings.Add((Name=M,Command="POLY SELECT MEMORY SET",Shift=True))
	Bindings.Add((Name=M,Command="ACTOR LEVELCURRENT"))
	Bindings.Add((Name=M,Command="ACTOR MOVETOCURRENT",Control=True))
	Bindings.Add((Name=N,Command="SELECT NONE",Shift=True))
	Bindings.Add((Name=O,Command="POLY SELECT MEMORY INTERSECT",Shift=True))
	Bindings.Add((Name=Q,Command="POLY SELECT REVERSE",Shift=True))
	Bindings.Add((Name=R,Command="POLY SELECT MEMORY RECALL",Shift=True))
	Bindings.Add((Name=S,Command="POLY SELECT ALL",Shift=True))
	Bindings.Add((Name=T,Command="POLY SELECT MATCHING TEXTURE",Shift=True))
	Bindings.Add((Name=U,Command="POLY SELECT MEMORY UNION",Shift=True))
	Bindings.Add((Name=W,Command="POLY SELECT ADJACENT WALLS",Shift=True))
	Bindings.Add((Name=X,Command="POLY SELECT MEMORY XOR",Shift=True))
	Bindings.Add((Name=Y,Command="POLY SELECT ADJACENT SLANTS",Shift=True))
	Bindings.Add((Name=Z,Command="ACTOR SELECT MATCHINGSTATICMESH ALLCLASSES",Shift=True))
	Bindings.Add((Name=C,Command="EDIT COPY",Control=True))
	Bindings.Add((Name=V,Command="EDIT PASTE",Control=True))
	Bindings.Add((Name=W,Command="DUPLICATE",Control=True))
	Bindings.Add((Name=X,Command="EDIT CUT",Control=True))
	Bindings.Add((Name=Y,Command="TRANSACTION REDO",Control=True))
	Bindings.Add((Name=Z,Command="TRANSACTION UNDO",Control=True))
	Bindings.Add((Name=A,Command="BRUSH ADD",Control=True))
	Bindings.Add((Name=S,Command="BRUSH SUBTRACT",Control=True))
	Bindings.Add((Name=I,Command="BRUSH FROM INTERSECTION",Control=True))
	Bindings.Add((Name=D,Command="BRUSH FROM DEINTERSECTION",Control=True))
	Bindings.Add((Name=P,Command="PREFAB SELECTACTORSINPREFABS",Shift=True))
	Bindings.Add((Name=End,Command="ACTOR ALIGN SNAPTOFLOOR ALIGN=0"))
	Bindings.Add((Name=End,Command="ACTOR ALIGN MOVETOGRID",Control=True))
	Bindings.Add((Name=Home,Command="CAMERA ALIGN"))
	Bindings.Add((Name=Home,Command="CAMERA ALIGN ACTIVEVIEWPORTONLY",Shift=True))
	Bindings.Add((Name=P,Command="MAP BRUSH GET",Control=True))
	Bindings.Add((Name=K,Command="ACTOR FIND KISMET",Control=True))
	Bindings.Add((Name=A,Command="ACTOR SELECT ALL FROMOBJ",Control=True,Shift=True))
	Bindings.Add((Name=B,Command="ACTOR SYNCBROWSER",Control=True))
	Bindings.Add((Name=Escape,Command="ACTOR DESELECT"))
	Bindings.Add((Name=TAB,Command="CTRLTAB SHIFTDOWN=FALSE",Control=True))
	Bindings.Add((Name=D,Command="SELECT NONE"))
}
