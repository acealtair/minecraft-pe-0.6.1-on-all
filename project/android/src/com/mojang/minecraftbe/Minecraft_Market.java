package com.mojang.minecraftbe;

import android.content.Intent;
import android.net.Uri;
import com.mojang.minecraftbe.MainActivity;

public class Minecraft_Market extends MainActivity {
	@Override
	public void buyGame() {
		final Uri buyLink = Uri.parse("market://details?id=com.mojang.minecraftbe");
        Intent marketIntent = new Intent( Intent.ACTION_VIEW, buyLink );
        startActivity(marketIntent);
	}
}
