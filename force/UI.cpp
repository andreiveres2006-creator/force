#include "UI.h"

Vector2 center_text_in_rect(Rectangle rect, float fontSize, const char* txt) {
	float X = rect.x + rect.width / 2 - MeasureText(txt, fontSize) / 2.f;
	float Y = rect.y + rect.height / 2 - fontSize / 2;
	
	return { X, Y };
}
Vector2 center_img_in_rect(Rectangle rect, Vector2 img_size, float scale) {
	float X = rect.x + rect.width / 2 - img_size.x / 2 * scale;
	float Y = rect.y + rect.height / 2 - img_size.y / 2 * scale;

	return { X, Y };
}

void upgrade_menu_UI::load_texture() {
	data[BOOST_AMOUNT].top_buttons.icon_texture = LoadTexture("forceAssets/icons/boost_upg.png");
	data[DAMAGE_MULTI].top_buttons.icon_texture = LoadTexture("forceAssets/icons/damage_upg.png");
	data[FORCE_MULTI].top_buttons.icon_texture = LoadTexture("forceAssets/icons/force_upg.png");
	data[MONEY_MULTI].top_buttons.icon_texture = LoadTexture("forceAssets/icons/money_upg.png");
	data[ARMOR_AMOUNT].top_buttons.icon_texture = LoadTexture("forceAssets/icons/armor_upg.png");
}

void upgrade_menu_UI::set_back_panels_txt() {
	strcpy(data[FORCE_MULTI].back_panel_txt, 
		"Evolueaza-ti forta de \ntragere, te va ajuta \nla o propulsie mai buna.\n (multiplica forta)");
	strcpy(data[MONEY_MULTI].back_panel_txt, 
		"Folosesti bani pentru \na face si mai multi bani.\n (multiplica castigul)");
	strcpy(data[BOOST_AMOUNT].back_panel_txt, 
		"Acest accesoriu te va \najuta la parcurgerea \njocului mai usor.");
	strcpy(data[ARMOR_AMOUNT].back_panel_txt, 
		"Foloseste armura \npentru a putea \nsupravietui mai mult.");
	strcpy(data[DAMAGE_MULTI].back_panel_txt, 
		"Te va ajuta sa dobori \nzidul de la final \nmai usor.\n (multiplica dauna)");
}

void upgrade_menu_UI::set_title_txt() {
	strcpy(data[FORCE_MULTI].title_txt, "PUTERE");
	strcpy(data[MONEY_MULTI].title_txt, "BANI");
	strcpy(data[BOOST_AMOUNT].title_txt, "PROPULSIE");
	strcpy(data[ARMOR_AMOUNT].title_txt, "ARMURA");
	strcpy(data[DAMAGE_MULTI].title_txt, "DAUNE");
}

void upgrade_menu_UI::create_top_buttons(Rectangle panel) {
	float width = panel.width / N_UPGRADES;
	for (int i = 0; i < N_UPGRADES; i++) {
		data[i].top_buttons.rect = {
			.x = panel.x + width * i,
			.y = panel.y,
			.width = width,
			.height = 30
		};
	}
}

void upgrade_menu_UI::create_back_panel(Vector2 size, Vector2 screen) {
	back_panel = {
			.x = screen.x - size.x - menu_screen_gap,
			.y = screen.y / 2 - size.y / 2,
			.width = size.x,
			.height = size.y
	};
}

void upgrade_menu_UI::draw_top_buttons() {
	for (int i = 0; i < N_UPGRADES; i++) {
		if (GuiButton(data[i].top_buttons.rect, "")) { //and it draws it
			upg_type = upgrades_type(i);
		}
		Vector2 icon_size = { data[i].top_buttons.icon_texture.width, data[i].top_buttons.icon_texture.height };
		Vector2 icon_pos = center_img_in_rect(data[i].top_buttons.rect, icon_size, data[i].icon_scale);
		DrawTextureEx(data[i].top_buttons.icon_texture, icon_pos, 0, data[i].icon_scale, WHITE);
	}
}

void upgrade_menu_UI::draw_back_panel(upgrade_data_ui upg_data) {
	GuiPanel(back_panel, "");

	DrawText("UPGRADEAZA", center_text_in_rect(back_panel, 50, "UPGRADEAZA").x, back_panel.y - 50, 50, BLACK);

	Vector2 title_txt_pos = center_text_in_rect(back_panel, 30, data[upg_type].title_txt);
	DrawText(data[upg_type].title_txt, title_txt_pos.x, back_panel.y + 50, 30, BLACK);
	
	Vector2 back_panel_txt_pos = center_text_in_rect(back_panel, 25, data[upg_type].back_panel_txt);
	DrawText(data[upg_type].back_panel_txt, back_panel_txt_pos.x, back_panel.y + 100, 25, BLACK);

	if (GuiButton(buy_rect, "")) upg_button_pressed = true;
	else upg_button_pressed = false;
	Vector2 buy_pos = center_text_in_rect(buy_rect, 30, "CUMPARA");
	DrawText("CUMPARA", buy_pos.x, buy_rect.y - 30, 30, BLACK);

	DrawText(TextFormat("PRET: %i", upg_data.price), back_panel.x + 10, back_panel.y + back_panel.height / 1.8, 25, DARKBLUE);
	float add_txt_offset = MeasureText(TextFormat("ADD: %.01f", upg_data.value), 25) + 10;
	DrawText(TextFormat("ADD: %.01f", upg_data.value), back_panel.x + back_panel.width - add_txt_offset, back_panel.y + back_panel.height / 1.8, 25, DARKBLUE);

	std::string track = "";
	track.append(std::to_string(upg_data.index));
	track.push_back('/');
	track.append(std::to_string(upg_data.size));
	Vector2 track_pos = center_text_in_rect(buy_rect, 40, track.c_str());
	DrawText(track.c_str(), track_pos.x, track_pos.y, 40, BLACK);

}

void upgrade_menu_UI::draw_player_info(player_info_ui plr_info) {
	DrawText(TextFormat("MONEY: %i", plr_info.money), 140, 40, 40, BLACK);
	const char* multi_txt = TextFormat("x%01.01f", plr_info.money_multi);
	float multi_txt_offset = MeasureText(multi_txt, 40) + 20;
	DrawText(multi_txt, 100 - multi_txt_offset, 40, 40, BLACK);

	DrawText(TextFormat("FORCE: %i", plr_info.force * plr_info.force_multi), 100, 120, 30, BLACK);
	DrawText(TextFormat("ARMOR: %i", plr_info.armor), 100, 160, 30, BLACK);
	DrawText(TextFormat("BOOST: %i", plr_info.boost), 100, 200, 30, BLACK);
}

int upgrade_menu_UI::get_upgrade_type() {
	return upg_type;
}

bool upgrade_menu_UI::is_upgrade_button_pressed() {
	return upg_button_pressed;
}

upgrade_menu_UI::upgrade_menu_UI() {
	Vector2 screen = { GetScreenWidth(), GetScreenHeight() };

	create_back_panel({ 300, 400 }, screen);
	create_top_buttons(back_panel);

	set_back_panels_txt();
	set_title_txt();

	Vector2 buy_size = { 150, 60 };
	buy_rect = {
		.x = back_panel.x + back_panel.width / 2 - buy_size.x / 2,
		.y = back_panel.y + back_panel.height - 100,
		.width = buy_size.x,
		.height = buy_size.y
	};
}

void upgrade_menu_UI::draw(Vector2 plr_pos, player_info_ui plr_info, upgrade_data_ui upg_data) {
	draw_back_panel(upg_data);
	draw_top_buttons();
	draw_player_info(plr_info);
}


void wall_health_UI::init(Vector2 screen, Vector2 size, int outline_thick, int health) {
	thick = outline_thick;
	init_health = health;

	health_size = {
		.x = size.x - 2 * thick,
		.y = size.y - 2 * thick
	};

	outline_rect = {
		.x = screen.x - size.x,
		.y = screen.y / 2 - size.y / 2,
		.width = size.x,
		.height = size.y
	};

	health_rect = {
		.x = outline_rect.x + thick,
		.y = outline_rect.y + thick,
		.width = health_size.x,
		.height = health_size.y,
	};
	
	first_health_pos = { health_rect.x, health_rect.y };
}

void wall_health_UI::update(int health) {
	health_rect.height = (float)health / init_health * health_size.y;
	health_rect.y = first_health_pos.y + (health_size.y - health_rect.height);
}

void wall_health_UI::draw() {
	DrawRectangleLinesEx(outline_rect, thick, BLACK);
	DrawRectangleRec(health_rect, DARKGRAY);
}

main_menu_UI::main_menu_UI() {
	Vector2 screen = { GetScreenWidth(), GetScreenHeight() };
	
	Vector2 start_size = { 300, 100 };
	start_button = {
		.x = screen.x / 2 - start_size.x / 2,
		.y = screen.y / 3 - start_size.y / 2,
		.width = start_size.x,
		.height = start_size.y
	};
	Vector2 exit_size = { 300, 100 };
	exit_button = {
		.x = screen.x / 2 - exit_size.x / 2,
		.y = screen.y / 1.5f - exit_size.y / 2,
		.width = exit_size.x,
		.height = exit_size.y
	};
}

bool main_menu_UI::get_start_pressed() {
	return start_pressed;
}

bool main_menu_UI::get_exit_pressed() {
	return exit_pressed;
}

void main_menu_UI::draw(Texture2D drag_text) {
	if (GuiButton(start_button, "")) {
		start_pressed = true;
	}
	else if (GuiButton(exit_button, "")) {
		exit_pressed = true;
	}
	Vector2 start_txt_pos = center_text_in_rect(start_button, 30, start_txt);
	Vector2 exit_txt_pos = center_text_in_rect(exit_button, 30, exit_txt);
	DrawText(start_txt, start_txt_pos.x, start_txt_pos.y, 30, BLACK);
	DrawText(exit_txt, exit_txt_pos.x, exit_txt_pos.y, 30, BLACK);

	DrawRectanglePro({ 850, 100, 100, 100 }, { 50, 50 }, 60, GREEN);
	DrawTexturePro(drag_text,
		{ 0, 0, (float)drag_text.width, (float)drag_text.height },
		{ 80, 300 , 200, 200},
		{ },
		0,
		WHITE
	);
}