# APEX tetrahedral authoring

The editor uses NVIDIA’s [APEX 1.4 common geometry sources](https://github.com/NVIDIAGameWorks/PhysX-3.4/tree/5e42a5f112351a223c19c17bb331e6c55037b8eb/APEX_1.4/common) at `5e42a5f112351a223c19c17bb331e6c55037b8eb`. The upstream BSD notice accompanies each source file and the staged bridge DLL.

Only iso-surface extraction, quadric simplification, tetrahedralization and their mesh hash, marching-cubes tables and triangle-distance/intersection helpers are built. `AuthoringFoundation.h` retains the upstream progress interface and its hierarchical adapter. These sources use the engine’s existing PhysX 4.1 foundation, containers, allocator and error callback rather than a second APEX or PhysX runtime. Iso-grid counts must fit the Win32 allocator and signed grid indices.
