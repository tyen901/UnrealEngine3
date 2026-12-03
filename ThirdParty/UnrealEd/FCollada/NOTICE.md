# COLLADA static import dependencies

- [FCollada FREE 3.05B](https://github.com/rdb/fcollada/tree/343096d926113ad94aebf1a58d3327bcc5ca631c), MIT. The original sources carry notices for Feeling Software, Sony Computer Entertainment America, and Autodesk Media Entertainment. See `FCollada/Pre-requisites and License.rtf` and the individual files in the pinned archive.
- [libxml2 2.15.4](https://download.gnome.org/sources/libxml2/2.15/), MIT. See `Copyright` and individual files in the pinned archive. FCollada's bundled older XML code and dynamically loaded add-ins are not used.

The standalone `RetailColladaStaticMesh` build target is enabled by `UE3_BUILD_RETAIL_COLLADA_IMPORT`. This does not register the original two-branch factory or add its dependencies to a normal Faithful build.

Skeletal-controller import validates COLLADA joint and weight input bounds before the FCollada XML reader indexes them.
