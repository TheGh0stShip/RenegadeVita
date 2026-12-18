#pragma once

// Player and soldier replication may complete on different network updates.
// Observe the original owners without creating a body or changing ownership.
template<class Player, class Soldier>
inline bool A31_Player_Bound(Player *player, Soldier *star, int local_id)
{
	return player && star && player->Get_GameObj() == star &&
		star->Get_Player_Data() == player && star->Get_Control_Owner() == local_id;
}
