#define _CRT_SECURE_NO_WARNINGS
#pragma once
#include <iostream>
#include <raygui.h>
#include <raylib.h>
#include <cstring>
#include <string>

Vector2 center_text_in_rect(Rectangle rect, float fontSize, const char* txt);
Vector2 center_img_in_rect(Rectangle rect);

struct top_button {
	Rectangle rect;
	Texture2D icon_texture;
};

enum upgrades_type {
	FORCE_MULTI = 0,
	MONEY_MULTI,
	DAMAGE_MULTI,
	ARMOR_AMOUNT,
	BOOST_AMOUNT,

	N_UPGRADES
};

struct panel_data{
	char back_panel_txt[101];
	char title_txt[101];

	top_button top_buttons;
	float icon_scale = 2;
};

struct upgrade_data_ui {
	int index;
	int size;
	float value;
	int price;
};

struct player_info_ui {
	int money;
	int force, armor, boost;
	float money_multi;
	int force_multi;
};

class upgrade_menu_UI {
public:
	upgrade_menu_UI();
	void load_texture();
	void draw(Vector2 plr_pos, player_info_ui plr_info, upgrade_data_ui upg_data);

	int get_upgrade_type();
	bool is_upgrade_button_pressed();
private:
	void create_top_buttons(Rectangle panel);
	void create_back_panel(Vector2 size, Vector2 screen);
	void set_back_panels_txt();
	void set_title_txt();
	void draw_top_buttons();
	void draw_back_panel(upgrade_data_ui upg_data);
	void draw_player_info(player_info_ui plr_info);
private:
	float menu_screen_gap = 40;
	bool upg_button_pressed = false;

	upgrades_type upg_type = FORCE_MULTI;
	Rectangle back_panel;
	Rectangle buy_rect;
	panel_data data[N_UPGRADES];
};



class wall_health_UI {
public:
	void init(Vector2 pos, Vector2 size, int outline_thick, int init_health);
	void draw();
	void update(int health);
private:
	Rectangle outline_rect;
	Rectangle health_rect;
	Vector2 first_health_pos;
	Vector2 health_size;
	float thick;
	int init_health;
};

class main_menu_UI {
public:
	main_menu_UI();
	void draw(Texture2D drag_text);
	bool get_start_pressed();
	bool get_exit_pressed();
private:
	Rectangle exit_button;
	bool start_pressed = false;
	char start_txt[10] = "INCEPE";
	Rectangle start_button;
	bool exit_pressed = false;
	char exit_txt[10] = "IESIRE";
};
