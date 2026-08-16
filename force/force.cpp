#define _CRT_SECURE_NO_WARNINGS
#define RAYGUI_IMPLEMENTATION

#include <raylib.h>
#include <raymath.h>
#include <iostream>
#include <math.h>
#include <unordered_map>
#include "UI.h"

using namespace std;

Vector2 screen = { 1020, 600 };

const int N_BIRDS = 40, N_PEOPLE = 30;
const int bird_value = 75, people_value = 35;

const int backward_impulse = -1, forward_impulse = 1;

const int LOOP = -1;

struct screen_fade {
	Color color;
	int start_a;
	int speed;

};

enum map_text_type {
	grass_flat,
	grass_bush,
	grass_tree,
	grass_turbine,
	grass_snow_blend,
	snow_sand_blend,
	snow_flat,
	snow_cabin,
	snow_tree,
	sand_flat,

	sky_fill,
	sky_star,
	ground_fill,

	N_MAPS
};

struct Anim_info {
	Rectangle source{};
	int frame_idx = 0;
	int c_frames = 0;
	int nr_plays = 0;
};

struct Enemy_info {
	Rectangle rect{};
	bool alive;
	float rot;

	Anim_info anim_data{};
	Texture2D texture;
};

struct Player_state {
	Vector2 drag_first_pos = {};
	Vector2 drag_last_pos = {};
	bool dragging = false;
	bool launch = false, stop = false;
	bool drag_in_radius = false;
	bool can_boost = false;
};

struct Player_physics {
	float a = 0, g = 0;
	float a_min = 1, a_trigger_decay = 50, a_decay = 1.2;
	float g_ground_friction = 2, a_ground_friction = 1.05;
};

struct Player {
	Rectangle rect;
	Vector2 ini_pos{};
	Vector2 dir{};
	float rot = 0;

	Player_physics physics;
	Player_state state;

	Texture2D texture;
	Anim_info anim_data;
	
	int distance = 0;

	int force = 2000;
	float boost_force = 1000;
};

struct Drag_zone {
	Vector2 pos;
	float radius;
	float sling_scale;
	Texture2D texture;
};

struct Ground {
	Rectangle rect;
	Texture2D texture;
};

enum game_state {
	MAIN_MENU = 0,
	UPGRADE_MENU,
	DRAG,
	LAUNCH_BEGIN,
	LAUNCH_STOP
};

struct {
	float width, thick;
	Vector2 pos;
	float offset;
	void init(float width, Vector2 pos, float thick) {
		this->pos = pos;
		this->width = width;
		this->thick = thick;
	}
	void update_offset(float layout_width, float plr_x) {
		offset = Clamp((width / layout_width) * plr_x, 0, width);
	}
	void draw() {
		DrawLineEx({ pos.x - width / 2, pos.y }, { pos.x + width / 2, pos.y }, thick, BLACK);
		DrawCircleV({pos.x - width / 2 + offset, pos.y}, 5, RED);
	}
} progress_bar_UI;

struct wall {
	Rectangle rect;
	Texture2D text_wall;
	Texture2D text_mini_stone1, text_mini_stone2;
	Texture2D hit_texture;
	Anim_info hit_anim_data;
	bool hit = false;
	Vector2 hit_pos;
	int health;
};

struct upgrade_info {
	int price;
	float value;
};

struct upgrade {
	int index = 0;
	int c_upg = 0;
	vector<upgrade_info> upgrades_info{};
};

struct game_upgrades {
	int add_force_multiplier = 1;
	float money_multiplier = 1;
	float damage_multi = 1;
	int armor_amount = 0;
	int boost_amount = 0;
};

struct game_info {
	game_state state;

	std::vector<std::vector<int>> map_layout;
	Texture2D map_text[101];
	float layout_width, layout_height;
	float map_width, map_height, map_scale;
	float fill_height, nr_height;

	Enemy_info birds[N_BIRDS], people[N_PEOPLE];
	Texture2D bird_text, people_text;
	int bird_value;

	Drag_zone drag_zone;
	Ground ground;

	Vector2 mouse_pos_world;
	Vector2 mouse_pos_screen;
	Camera2D camera;

	Player player;
	game_upgrades upgrades;
	int money;

	wall wall;
	wall_health_UI wall_health_UI;

	upgrade_menu_UI upgrade_ui;
	upgrade upgrade_data[N_UPGRADES];
	upgrade* upgrade_selected = NULL;

	main_menu_UI menu_ui;
	screen_fade open, start, victory;
	float max_height_limit;
	bool win;
};

float two_points_distance(Vector2 A, Vector2 B) {
	return sqrt(pow(B.x - A.x, 2) + pow(B.y - A.y, 2));
}

void screen_fade_out(screen_fade& fade) {
	fade.color.a = fade.start_a;
	if (fade.color.a <= 0) return;
	DrawRectangleV({ 0, 0 }, screen, fade.color);
	fade.start_a -= fade.speed;
	if (fade.start_a - fade.speed < 0) {
		fade.start_a = 0;
	}
}

void screen_fade_in(screen_fade& fade) {
	fade.color.a = fade.start_a;
	if (fade.color.a >= 255) return;
	DrawRectangleV({ 0, 0 }, screen, fade.color);
	fade.start_a += fade.speed;
	if (fade.start_a + fade.speed > 255) {
		fade.start_a = 255;
	}
}

void reset_player_state(Player_state& state) {
	state.dragging = false;
	state.drag_in_radius = false;
	state.drag_first_pos = {};
	state.drag_last_pos = {};
	state.launch = false;
	state.stop = false;
	state.can_boost = true;
}

bool can_load_upg(upgrade upg) {
	return (upg.index >= 0);
}

void load_upg(upgrade data[], game_upgrades& upg) {
	if(can_load_upg(data[FORCE_MULTI]))
		upg.add_force_multiplier = data[FORCE_MULTI].upgrades_info[data[FORCE_MULTI].index].value;

	if (can_load_upg(data[MONEY_MULTI]))
		upg.money_multiplier = data[MONEY_MULTI].upgrades_info[data[MONEY_MULTI].index].value;

	if (can_load_upg(data[ARMOR_AMOUNT]))
		upg.armor_amount = data[ARMOR_AMOUNT].upgrades_info[data[ARMOR_AMOUNT].index].value;

	if (can_load_upg(data[BOOST_AMOUNT]))
		upg.boost_amount = data[BOOST_AMOUNT].upgrades_info[data[BOOST_AMOUNT].index].value;

	if (can_load_upg(data[DAMAGE_MULTI]))
		upg.damage_multi = data[DAMAGE_MULTI].upgrades_info[data[DAMAGE_MULTI].index].value;
}

void reset_player(Player& player) {
	reset_player_state(player.state);
	player.rect.x = player.ini_pos.x;
	player.rect.y = player.ini_pos.y;
	player.dir = {};
	player.distance = 0;

}
void reset_camera(Camera2D& camera) {
	camera.target = {};
	camera.offset = {};
	camera.zoom = 1;
	camera.rotation = 0;
}

bool check_player_reset(Player player, int reset_key) {
	return player.state.stop && (IsKeyPressed(reset_key) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

bool player_out_of_lobby(Rectangle plr_rect, Vector2 lobby_pos) {
	return plr_rect.x > screen.x || plr_rect.y + plr_rect.height < 0;
}

void update_camera(game_info& game) { 
	if (player_out_of_lobby(game.player.rect, screen)) {
		float offset_plr_x = 200;
		game.camera.zoom = 1;
		game.camera.target = { game.player.rect.x, game.player.rect.y };
		game.camera.offset = { offset_plr_x, screen.y / 2 - game.player.rect.width / 2 };

		if (game.player.rect.x >= game.wall.rect.x - game.map_width / 2) {
			game.camera.target.x = game.wall.rect.x - game.map_width / 2;
		}
		if (game.player.rect.y < game.max_height_limit) {
			game.camera.target.y = game.max_height_limit;
		}
		if (game.player.rect.x - offset_plr_x < 0) {
			game.camera.target.x = offset_plr_x;
		}
	}
	else {
		game.camera.target = {};
		game.camera.offset = {};
	}
}

bool in_drag_range(Vector2 pos, const int radius, Vector2 mouse_pos) {
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointCircle(mouse_pos, pos, radius))
		return true;
	return false;
}
bool drag_input() {
	return IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

bool start_drag(game_info& game) {
	bool can_drag = in_drag_range(game.drag_zone.pos, game.drag_zone.radius, game.mouse_pos_world);

	if (can_drag && drag_input()) {
		game.player.state.drag_first_pos = game.mouse_pos_world;
		return true;
	}
	return false;
}

void drag_player(game_info& game) {
	Player* plr = &game.player;
	if (!drag_input()) {
		plr->state.launch = true;
		plr->state.dragging = false;
		plr->state.drag_last_pos = game.mouse_pos_world;
		plr->state.drag_last_pos.x = Clamp(plr->state.drag_last_pos.x, 0, screen.x);
		plr->state.drag_last_pos.y = Clamp(plr->state.drag_last_pos.y, 0, screen.y);
		plr->dir = Vector2Normalize(Vector2Subtract(plr->state.drag_first_pos, plr->state.drag_last_pos));
		float add_force = two_points_distance(plr->state.drag_first_pos, plr->state.drag_last_pos);
		plr->physics.a = plr->force + (game.upgrades.add_force_multiplier * add_force);
	}
	else {
		plr->rect.x = plr->state.drag_first_pos.x - plr->rect.width / 2;
		plr->rect.y = plr->state.drag_first_pos.y - plr->rect.height / 2;
	}
}

void launch_player(Player& player, Ground ground) {
	//cout << player.physics.g << endl;
	if (player.state.stop) return;
	float dfr = GetFrameTime();

	player.rect.x += dfr * player.dir.x * player.physics.a;
	player.rect.y += dfr * player.dir.y * player.physics.a + player.physics.g;

	if (player.physics.a <= player.physics.a_trigger_decay)
		player.physics.a /= player.physics.a_decay;

	if (player.physics.a <= player.physics.a_min) {
		player.physics.a = 0;
		if (player.physics.g <= 0) player.state.stop = true;
	}

	player.physics.a /= 1.02;
	player.physics.g += 0.1;

	if (ground.rect.y - (player.rect.y + player.rect.height) <= 0.1) {
		player.rect.y = ground.rect.y - player.rect.height;
		player.dir.y = -1;
		player.physics.g = -player.physics.g;
		player.physics.g /= player.physics.g_ground_friction;
		player.physics.a /= player.physics.a_ground_friction;
	}
	if (player.physics.g <= 0.05) player.physics.g = 0;
}

void birds_setup(Enemy_info birds[], Texture2D text, Ground ground) {
	Vector2 size = { 130, 75 };
	Vector2 pos = { 0 , 0 };

	for (int i = 0; i < N_BIRDS; i++) {
		birds[i].alive = true;
		birds[i].rot = 0;
		birds[i].texture = text;
		birds[i].anim_data.source = { 0, 16, 16, 16 };
		birds[i].anim_data.nr_plays = LOOP;

		if (i > 0) {
			float offset_multiplier = GetRandomValue(11, 20) / 25.f;
			pos.x = birds[i - 1].rect.x + screen.x * offset_multiplier;
		}
		else {
			pos.x = 2 * screen.x;
		}
		pos.y = GetRandomValue(ground.rect.y - screen.y, -screen.y * 10);

		birds[i].rect = { pos.x, pos.y, size.x, size.y };
	}
}
void people_setup(Ground ground, Enemy_info people[], Texture2D text) {
	Vector2 size = { 100, 120 };
	Vector2 pos = { 0 , 0 };

	for (int i = 0; i < N_PEOPLE; i++) {
		people[i].alive = true;
		people[i].texture = text;
		people[i].anim_data.source = { 0, 0, 48, 35 };
		people[i].anim_data.nr_plays = LOOP;

		if (i > 0) {
			float offset_multiplier = GetRandomValue(10, 30) / 10.f;
			pos.x = people[i - 1].rect.x + screen.x * offset_multiplier;
		}
		else {
			pos.x = 2.5 * screen.x;
		}
		pos.y = ground.rect.y - size.y;

		people[i].rect = { pos.x, pos.y, size.x, size.y };
	}
}

void play_anim(Anim_info* info, int n_frames, float time_length) {
	if (info->nr_plays == 0) return;

	info->source.x = info->source.width * info->frame_idx;
	info->c_frames++;

	if (info->c_frames > (int)((GetFPS() / n_frames) * time_length)) {
		info->c_frames = 0;
		info->frame_idx++;
	}

	if (info->frame_idx >= n_frames) {
		if (info->nr_plays > 0)
			info->nr_plays--;
		info->frame_idx = 0;
	}
}

void collision_player_enemy(Player& plr, game_upgrades& upgrades, Enemy_info& enemy, int& money, int money_multi, int e_value) {
	if (CheckCollisionRecs(plr.rect, enemy.rect) && enemy.alive) {
		enemy.alive = false;
		money += e_value * money_multi;
		if (upgrades.armor_amount > 0) {
			upgrades.armor_amount -= 1;
		}
		else {
			plr.physics.a /= 2;
		}
	}
}

void bird_update(game_info& game) {
	for (int i = 0; i < N_BIRDS; i++) {
		collision_player_enemy(game.player, game.upgrades, game.birds[i], game.money, game.upgrades.money_multiplier, bird_value);
		if (!game.birds[i].alive) {
			if (game.birds[i].rect.y + game.birds[i].rect.height < game.ground.rect.y) {
				game.birds[i].rect.y += 4;
				game.birds[i].rot += 10;
			}
			else game.birds[i].rect.y = game.ground.rect.y - game.birds[i].rect.height;
		}
		if (game.birds[i].alive && game.player.rect.x + screen.x > game.birds[i].rect.x) {
			game.birds[i].rect.x -= 6;
		}
		play_anim(&game.birds[i].anim_data, 8, 0.5);
	}
}

void people_update(game_info& game) {
	for (int i = 0; i < N_PEOPLE; i++) {
		collision_player_enemy(game.player, game.upgrades, game.people[i], game.money, game.upgrades.money_multiplier, people_value);
		if (game.player.rect.x + screen.x > game.people[i].rect.x) {
			game.people[i].rect.x -= 3;
		}
		play_anim(&game.people[i].anim_data, 6, 1);
	}
}

float get_maps_width(std::vector<std::vector<int>> map, float one_map_width) {
	float maps_width = 0;
	for (int biom = 0; biom < map.size(); biom++)
		maps_width += map[biom].size() * one_map_width;
	return maps_width;
}

void init_ground(Ground& ground) {
	ground = {
		.rect = {
			.x = 0,
			.y = screen.y / 1.3f,
			.width = screen.x * 200,
			.height = screen.y,
		},
		.texture = {}
	};
}

void init_drag_zone(Drag_zone& drag_zone, float ground_posY) {
	float radius = 150;
	float sling_scale = 5;
	drag_zone = {
		.pos = {screen.x / 3, ground_posY - radius + 70},
		.radius = radius,
		.sling_scale = sling_scale,
		.texture = LoadTexture("forceAssets/sling.png")
	};
}

void init_player(Player& player, Vector2 size, Vector2 circle_pos, float radius) {
	player.ini_pos = { circle_pos.x - radius + 70, circle_pos.y - size.y / 2 };
	player.rect = {
		.x = player.ini_pos.x,
		.y = player.ini_pos.y,
		.width = size.x,
		.height = size.y
	};
	player.anim_data.source = {  };

}

void init_map(game_info& game) {
	game.map_layout = {
		{grass_flat, grass_flat, grass_bush, grass_tree, grass_flat, grass_turbine, grass_bush, grass_flat, grass_snow_blend},
		{snow_flat, snow_tree, snow_tree, snow_cabin, snow_flat, snow_tree, snow_flat, snow_flat, snow_sand_blend},
		{sand_flat}
	};

	game.map_scale = screen.y / (float)game.map_text[0].height;
	game.map_width = game.map_text[0].width * game.map_scale;
	game.map_height = game.map_text[0].height * game.map_scale;
	game.nr_height = 10;

	game.layout_width = get_maps_width(game.map_layout, game.map_text[0].width) * game.map_scale;
	game.layout_height = 3 * (game.nr_height * game.map_height) + game.map_height;

	game.max_height_limit = -(2 * game.nr_height - 1) * game.map_height;
}

void game_reestablish(game_info& game) {
	reset_player(game.player);
	load_upg(game.upgrade_data, game.upgrades);

	reset_camera(game.camera);

	birds_setup(game.birds, game.bird_text, game.ground);
	people_setup(game.ground, game.people, game.people_text);
	
	game.wall.hit = false;
	game.wall.hit_anim_data.nr_plays = 1;
}

void load_textures(game_info& game) {
	game.bird_text = LoadTexture("forceAssets/Bird/BirdSprite.png");
	game.people_text = LoadTexture("forceAssets/enemy/Mummy/Mummy_walk.png");
	
	game.map_text[grass_flat] = LoadTexture("forceAssets/background/Grass/flat.png");
	game.map_text[grass_tree] = LoadTexture("forceAssets/background/Grass/tree.png");
	game.map_text[grass_turbine] = LoadTexture("forceAssets/background/Grass/windmill.png");
	game.map_text[grass_bush] = LoadTexture("forceAssets/background/Grass/bush.png");
	game.map_text[snow_flat] = LoadTexture("forceAssets/background/Snow/flat.png");
	game.map_text[snow_tree] = LoadTexture("forceAssets/background/Snow/tree.png");
	game.map_text[snow_cabin] = LoadTexture("forceAssets/background/Snow/cabin.png");
	game.map_text[grass_snow_blend] = LoadTexture("forceAssets/background/Blending/grass_snow.png");
	game.map_text[snow_sand_blend] = LoadTexture("forceAssets/background/Blending/snow_sand.png");
	game.map_text[sky_fill] = LoadTexture("forceAssets/background/sky.png");
	game.map_text[ground_fill] = LoadTexture("forceAssets/background/ground.png");
	game.map_text[sand_flat] = LoadTexture("forceAssets/background/Sand/flat.png");
	game.map_text[sky_star] = LoadTexture("forceAssets/background/sky_star.png");

	game.wall.text_wall = LoadTexture("forceAssets/wall/wall.png");
	game.wall.text_mini_stone1 = LoadTexture("forceAssets/wall/mini_stone1.png");
	game.wall.text_mini_stone2 = LoadTexture("forceAssets/wall/mini_stone2.png");
	game.wall.hit_texture = LoadTexture("forceAssets/wall/hit_dust_anim.png");

	game.upgrade_ui.load_texture();
}
void init_upgrade_data(upgrade data[]) {
	for (int i = 0; i < N_UPGRADES; i++) {
		data[i].index = -1;
	}
	data[FORCE_MULTI].upgrades_info = {
		{ 100, 3 }, {300, 5}, {600, 7}, {1000, 10}, {2000, 15}, {3000, 20},
		{ 4000, 25 }, {5000, 30}, {7000, 40}, {1000, 50}
	};
	data[ARMOR_AMOUNT].upgrades_info = {
		{ 250, 1 }, {500, 2}, {1000, 3}, {2000, 4}, {5000, 7}
	};
	data[BOOST_AMOUNT].upgrades_info = {
		{ 500, 1 }, {1500, 3}, {5000, 5}
	};
	data[MONEY_MULTI].upgrades_info = {
		{ 150, 2 }, {200, 5}, {400, 7}, {700, 8.5}, {1000, 10},
		{2500, 12.5}, {5000, 15}, {6000, 22.5}, {10000, 30}
	};
	data[DAMAGE_MULTI].upgrades_info = {
		{5000, 3}, {10000, 5}, {12000, 10}
	};
}

void init_wall(wall& wall, float layout_width, float map_height, int nr_height, float map_width) {
	wall.rect = {
		.x = layout_width - map_width,
		.y =  2 * (-map_height * nr_height),
		.width = 500,
		.height = 2 * (map_height * nr_height) + map_height,
	};
	wall.hit_anim_data.source = { 0, 0, 32, 32 };
	wall.hit_anim_data.nr_plays = 1;
	wall.health = 1000;

	wall.hit = false;
}

void init_game(game_info& game) {
	game.state = MAIN_MENU;
	game.win = false;
	game.money = 50;

	load_textures(game);

	init_ground(game.ground);
	init_drag_zone(game.drag_zone, game.ground.rect.y);
	init_player(game.player, { 30, 30 }, game.drag_zone.pos, game.drag_zone.radius);
	init_map(game);
	init_wall(game.wall, game.layout_width, game.map_height, game.nr_height, game.map_width);
	init_upgrade_data(game.upgrade_data);

	progress_bar_UI.init(350, { screen.x / 2, 20 }, 3);
	game.wall_health_UI.init(screen, {50, 300}, 5, game.wall.health);

	game.open = {
		.color = BLACK,
		.start_a = 255,
		.speed = 2
	};
	game.start = {
		.color = WHITE,
		.start_a = 255,
		.speed = 4
	};
	game.victory = {
		.color = WHITE,
		.start_a = 0,
		.speed = 2
	};
}

void draw_drag_zone(Drag_zone drag_zone, Player plr, Vector2 mouse_pos) {
	Vector2 sling_pos = {
		.x = drag_zone.pos.x - drag_zone.texture.width * drag_zone.sling_scale / 2,
		.y = drag_zone.pos.y - drag_zone.texture.height * drag_zone.sling_scale / 2
	};
	//DrawRectangleV(sling_pos, { drag_zone.texture.width * drag_zone.sling_scale, drag_zone.texture.height * drag_zone.sling_scale }, RED);
	//DrawCircleGradient(drag_zone.pos.x, drag_zone.pos.y, drag_zone.radius, WHITE, GRAY);
	DrawTextureEx(
		drag_zone.texture,
		sling_pos,
		0,
		drag_zone.sling_scale,
		WHITE
	);
}
void draw_ground(Ground ground) {
	DrawLineV({ ground.rect.x, ground.rect.y }, { ground.rect.width, ground.rect.y }, BLACK);
}
void draw_player(Player plr) {
	DrawRectangleRec(plr.rect, GREEN);
	DrawTexturePro(
		plr.texture,
		plr.anim_data.source,
		plr.rect,
		{},
		plr.rot,
		WHITE
	);
}
void draw_birds(Enemy_info birds[]) {
	for (int i = 0; i < N_BIRDS; i++) {
		Vector2 origin = { birds[i].rect.width / 2, birds[i].rect.height / 2 };
		float new_x = birds[i].rect.x + origin.x;
		float new_y = birds[i].rect.y + origin.y;
		//DrawRectanglePro({ new_x, new_y, birds[i].rect.width, birds[i].rect.height }, origin, birds[i].rot, BLUE);
		DrawTexturePro(
			birds[i].texture,
			birds[i].anim_data.source,
			{ new_x, new_y, birds[i].rect.width, birds[i].rect.height + 20 },
			origin,
			birds[i].rot, WHITE);
	}
}
void draw_people(Enemy_info people[]) {
	for (int i = 0; i < N_PEOPLE; i++) {
		//DrawRectangleRec(people[i].rect, PURPLE);
		DrawTexturePro(
			people[i].texture,
			people[i].anim_data.source,
			{ people[i].rect.x - people[i].rect.width, people[i].rect.y, 2 * people[i].rect.width, people[i].rect.height},
			{},
			0,
			WHITE);
	}
}

void draw_wall(wall wall, Rectangle plr_rect, float plr_a) {
	//DrawRectangleRec(wall.rect, RED);
	
	//offset so i can go trough wall text
	wall.rect.x -= 100;

	DrawTexturePro(
		wall.text_wall,
		{ 0, 0, 42, 144 },
		wall.rect,
		{},
		0,
		WHITE
	);

	Vector2 hit_size = { Clamp((int)(plr_a / 5), 0, 1000), Clamp((int)(plr_a / 5), 0, 1000)};
	if (wall.hit && wall.hit_anim_data.nr_plays > 0) {
		DrawTexturePro(
			wall.hit_texture,
			wall.hit_anim_data.source,
			{wall.hit_pos.x - hit_size.x + 20, wall.hit_pos.y - hit_size.y / 2, hit_size.x, hit_size.y},
			{},
			0,
			WHITE
		);
	}
}

void draw_map(game_info game) {
	int count_maps = 0;
	for (int biom = 0; biom < game.map_layout.size(); biom++) {
		for (int type = 0; type < game.map_layout[biom].size(); type++) {
			DrawTextureEx(
				game.map_text[game.map_layout[biom][type]],
				{ (float)game.map_text[game.map_layout[biom][type]].width * game.map_scale * count_maps, 0 },
				0,
				game.map_scale,
				WHITE
			);
			count_maps++;
		}
	}
	
	for (int i = 1; i <= game.nr_height; i++) {
		for (int j = 0; j < count_maps; j++) {
			DrawTexturePro(
				game.map_text[ground_fill],
				{ 0, 0, (float)game.map_text[0].width, (float)game.map_text[0].height },
				{ game.map_width * j, game.map_height * i, game.map_width, game.map_height },
				{ },
				0,
				WHITE
			);
			DrawTexturePro(
				game.map_text[sky_fill],
				{ 0, 0, (float)game.map_text[0].width, (float)game.map_text[0].height },
				{ game.map_width * j, -game.map_height * i, game.map_width, game.map_height },
				{ },
				0,
				WHITE
			);
			DrawTexturePro(
				game.map_text[sky_star],
				{ 0, 0, (float)game.map_text[0].width, (float)game.map_text[0].height },
				{ 0 + game.map_width * j, -(game.nr_height * game.map_height) - game.map_height * (i), game.map_width, game.map_height },
				{ },
				0,
				WHITE
			);
		}
	}
}

bool can_buy_upgrade(upgrade* upg, int game_money) {
	return upg->c_upg < upg->upgrades_info.size() && 
		   game_money - upg->upgrades_info[upg->index + 1].price >= 0;
}

void buy_upgrade(game_info& game) {
	game.upgrade_selected->index += 1;
	game.upgrade_selected->c_upg += 1;
	game.money -= game.upgrade_selected->upgrades_info[game.upgrade_selected->index].price;
}

int damage_wall(float plr_a, float distance) {
	return plr_a / distance;
}

void add_impuls_orizontal(Player& player, int dir, float impulse_force) {
	player.dir.x = dir;
	player.physics.a = impulse_force;
}

void handle_player_wall_collision(Player& player, wall& wall, float damage_multi) {
	if (!CheckCollisionRecs(player.rect, wall.rect)) return;
	if (wall.hit) return;

	wall.hit = true;

	wall.hit_pos = { player.rect.x + player.rect.width / 2, player.rect.y + player.rect.height / 2};
	player.rect.x = wall.rect.x - player.rect.width;
	player.state.can_boost = false;
	//player.state.stop = true;

	add_impuls_orizontal(player, backward_impulse, player.physics.a / 2);

	float damage_to_wall = damage_wall(player.physics.a, player.distance) * damage_multi;

	if (wall.health - damage_to_wall >= 0) {
		wall.health -= damage_to_wall;
	}
	else wall.health = 0;

}

void handle_player_boost(Player& player, game_upgrades& upgrades) {
	if (!player.state.can_boost) return;
	if (upgrades.boost_amount <= 0 || player.state.stop) return;
	if (!IsKeyPressed(KEY_SPACE)) return;

	upgrades.boost_amount -= 1;
	add_impuls_orizontal(player, forward_impulse, player.physics.a + player.boost_force);
}

void update_game(game_info& game) {
	switch (game.state) {
	case MAIN_MENU:
		if (game.menu_ui.get_exit_pressed())
			CloseWindow();
		else if (game.menu_ui.get_start_pressed())
			game.state = UPGRADE_MENU;
		break;
	case UPGRADE_MENU:
		if (game.start.start_a > 0) break;

		if (start_drag(game)) game.state = DRAG;
	{
		int upgrade_type = game.upgrade_ui.get_upgrade_type();
		game.upgrade_selected = &game.upgrade_data[upgrade_type];

		if (game.upgrade_ui.is_upgrade_button_pressed() == false) break;

		if (can_buy_upgrade(game.upgrade_selected, game.money)) {
			buy_upgrade(game);
			load_upg(game.upgrade_data, game.upgrades);
		}
	}
		break;
	case DRAG:
		drag_player(game);
		if (game.player.state.launch) game.state = LAUNCH_BEGIN;

		break;
	case LAUNCH_BEGIN:
		launch_player(game.player, game.ground);
		handle_player_boost(game.player, game.upgrades);

		bird_update(game);
		people_update(game);
		
		handle_player_wall_collision(game.player, game.wall, game.upgrades.damage_multi);
		game.wall_health_UI.update(game.wall.health);

		if (game.wall.hit) {
			play_anim(&game.wall.hit_anim_data, 4, 0.2);
		}
		game.player.distance = Clamp(game.player.rect.x - game.player.ini_pos.x, 0, INT_MAX) / 100;

		if (game.wall.health <= 0) game.win = true;

		if (game.player.state.stop && check_player_reset(game.player, KEY_SPACE) 
			|| game.player.rect.x > game.layout_width + game.wall.rect.width / 2) {
			game.state = UPGRADE_MENU;
			game.money += 2 * game.upgrades.money_multiplier * game.player.distance;
			game_reestablish(game);
		}
		break;
	}

	update_camera(game);
	progress_bar_UI.update_offset(game.layout_width, game.player.rect.x);
}

void draw_end_text() {
	float scale = 50;
	const char title_txt[] = "VICTORIE!!!";
	const char sub_txt[] = "MULTUMESC  PENTRU  ATENTIE.";
	const char name_txt[] = "Veres  Darius  Andrei";
	int title_width = MeasureText(title_txt, scale);
	int subtext_width = MeasureText(sub_txt, scale);
	int name_width = MeasureText(name_txt, scale);
	DrawText(title_txt, screen.x / 2 - title_width / 2, screen.y / 4, scale, BLACK);
	DrawText(sub_txt, screen.x / 2 - subtext_width / 2, screen.y / 4 + scale, scale, BLACK);
	DrawText(name_txt, screen.x / 2 - name_width / 2, screen.y / 4 + (2 * scale), scale, BLACK);
}

void draw_game2D(game_info game) {
	draw_map(game);
	draw_drag_zone(game.drag_zone, game.player, game.mouse_pos_world);
	//draw_ground(game.ground);

	draw_birds(game.birds);
	draw_people(game.people);

	draw_wall(game.wall, game.player.rect, game.player.physics.a);

	draw_player(game.player);
}

void draw_gameScreen(game_info& game) {
	switch (game.state) {
	case MAIN_MENU:
		DrawRectangleV({ 0, 0 }, screen, WHITE);
		game.menu_ui.draw(game.drag_zone.texture);
		screen_fade_out(game.open);
		break;
	case UPGRADE_MENU:
	{
		screen_fade_out(game.start);
		if (game.start.start_a > 0) break;

		upgrade* current_upg = game.upgrade_selected;
		if (current_upg == NULL) break;

		int nr_upgrades = current_upg->upgrades_info.size();
		int index = current_upg->index + 1;
		if (index == nr_upgrades) index = nr_upgrades - 1;

		player_info_ui plr_info = {
			.money = game.money,
			.force = game.player.force,
			.armor = game.upgrades.armor_amount,
			.boost = game.upgrades.boost_amount,
			.money_multi = game.upgrades.money_multiplier,
			.force_multi = game.upgrades.add_force_multiplier
		};

		game.upgrade_ui.draw(
			{ game.player.rect.x, game.player.rect.y },
			plr_info,
			{
			.index = current_upg->c_upg,
			.size = nr_upgrades,
			.value = current_upg->upgrades_info[index].value,
			.price = current_upg->upgrades_info[index].price,
			}
		);
	}
		break;
	case DRAG:
		DrawLineEx(game.player.state.drag_first_pos, game.mouse_pos_world, 5, RED);

		break;
	case LAUNCH_BEGIN:
	{
		progress_bar_UI.draw();
		game.wall_health_UI.draw();

		float offset_money = MeasureText(TextFormat("Money: %i", game.money), 28) / 2.f;
		float offset_dist = MeasureText(TextFormat("Distance: %i", game.player.distance), 28) / 2.f;
		DrawText(TextFormat("Money: %i", game.money), screen.x / 2 - offset_money, 40, 28, BLACK);
		DrawText(TextFormat("Distance: %i", game.player.distance), screen.x / 2 - offset_dist, 75, 28, BLACK);

		float offset_armor = progress_bar_UI.width / 2 + (2 * MeasureText(TextFormat("Armor %i", game.upgrades.armor_amount), 35));
		float offset_boost = progress_bar_UI.width / 2 + MeasureText(TextFormat("Boost %i", game.upgrades.boost_amount), 35);
		DrawText(TextFormat("Armor: %i", game.upgrades.armor_amount), screen.x / 2 - offset_armor, progress_bar_UI.pos.y, 35, BLACK);
		DrawText(TextFormat("Boost: %i", game.upgrades.boost_amount), screen.x / 2 + offset_boost, progress_bar_UI.pos.y, 35, BLACK);
	
		if (game.player.state.stop) {
			char txt[] = "APASA: SPACE SAU CLICK PENTRU RESET";
			float scale = 40;
			float txt_width = MeasureText(txt, scale);
			DrawText(txt, screen.x / 2 - txt_width / 2, screen.y / 4 - scale / 2, scale, BLACK);
		}
	}
		break;
	}
	if (game.win) {
		if (game.victory.start_a == 255) {
			DrawRectangleV({ 0, 0 }, screen, WHITE);
			draw_end_text();
		}
		screen_fade_in(game.victory);
	}
}

int main() {
	InitWindow(screen.x, screen.y, "");
	SetTargetFPS(60);

	game_info game;
	init_game(game);
	game_reestablish(game);

	//game.birds[0].rect = { 500, 100, 130, 75 };
	//game.people[0].rect = { 500, 100, 100, 120 };

	while (!WindowShouldClose()) {
		//update

		screen = { (float)GetScreenWidth(), (float)GetScreenHeight() };

		game.mouse_pos_screen = GetMousePosition();
		game.mouse_pos_world = GetScreenToWorld2D(game.mouse_pos_screen, game.camera);
		//cout << game.mouse_pos_world.x << " " << game.mouse_pos_world.y << endl;

		update_game(game);

		//game.camera.zoom = 0.03;
		//game.camera.offset = { 0, 200 };

		//draw
		BeginDrawing();
			ClearBackground(WHITE);
			BeginMode2D(game.camera);
				draw_game2D(game);
			EndMode2D();
			draw_gameScreen(game);
		EndDrawing();
	}
	CloseWindow();
}