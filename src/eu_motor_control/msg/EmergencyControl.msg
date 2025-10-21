# 紧急控制消息
string[] names           # 电机名称列表
int32[] slave_ids        # 从站ID列表
int32 command_type       # 命令类型: 1=获取状态, 2=故障重置, 3=快速停机
int32[] slave_states     # 从站状态列表（对应eth_State枚举）
bool success             # 操作是否成功
