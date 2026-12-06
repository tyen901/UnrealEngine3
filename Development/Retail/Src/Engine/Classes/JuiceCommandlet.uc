class JuiceCommandlet extends Commandlet
	transient;

event int Main(string Params)
{
	Class'Engine.JuiceSubsystem'.static.GetBuildInfo();
	return 0;
}
