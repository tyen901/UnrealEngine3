class Subsystem extends Object
	abstract
	native
	transient
	inherits(FExec);

cpptext
{

	virtual void Tick( FLOAT DeltaTime )
	{}

	virtual UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar ) { return 0; }

}
