interface OnlineSystemInterface
	dependson(OnlineSubsystem);

function bool HasLinkConnection();

delegate OnLinkStatusChange(bool bIsConnected);

function AddLinkStatusChangeDelegate(delegate<OnLinkStatusChange> LinkStatusDelegate);

function ClearLinkStatusChangeDelegate(delegate<OnLinkStatusChange> LinkStatusDelegate);

delegate OnExternalUIChange(bool bIsOpening);

function DispatchExternalUIChange(bool bIsOpening);

function AddExternalUIChangeDelegate(delegate<OnExternalUIChange> ExternalUIDelegate);

function ClearExternalUIChangeDelegate(delegate<OnExternalUIChange> ExternalUIDelegate);

function OnlineSubsystem.ENetworkNotificationPosition GetNetworkNotificationPosition();

function SetNetworkNotificationPosition(OnlineSubsystem.ENetworkNotificationPosition NewPos);

delegate OnControllerChange(int ControllerId, bool bIsConnected);

function AddControllerChangeDelegate(delegate<OnControllerChange> ControllerChangeDelegate);

function ClearControllerChangeDelegate(delegate<OnControllerChange> ControllerChangeDelegate);

function bool IsControllerConnected(int ControllerId);

delegate OnConnectionStatusChange(OnlineSubsystem.EOnlineServerConnectionStatus ConnectionStatus);

function AddConnectionStatusChangeDelegate(delegate<OnConnectionStatusChange> ConnectionStatusDelegate);

function ClearConnectionStatusChangeDelegate(delegate<OnConnectionStatusChange> ConnectionStatusDelegate);

function OnlineSubsystem.ENATType GetNATType();

delegate OnStorageDeviceChange();

function AddStorageDeviceChangeDelegate(delegate<OnStorageDeviceChange> StorageDeviceChangeDelegate);

function ClearStorageDeviceChangeDelegate(delegate<OnStorageDeviceChange> StorageDeviceChangeDelegate);
