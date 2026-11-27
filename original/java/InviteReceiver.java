package com.namcobandaigames.dragonballtap.apk;

import android.app.NotificationManager;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

/**
 * InviteReceiver
 *
 * Recebe intents da notificação:
 *  - ACCEPT → chama OnlineLobbyClient.accept(fromNick)
 *  - REFUSE → chama OnlineLobbyClient.refuse(fromNick)
 *
 * Compatível com Android 5 → Android 14.
 * Mantém tudo 100% compatível com o OnlineLobbyClient atual.
 */
public class InviteReceiver extends BroadcastReceiver {

    @Override
    public void onReceive(Context ctx, Intent i) {

        if (i == null) return;

        String action = i.getAction();
        String from    = i.getStringExtra("nick");

        OnlineLobbyClient client = OnlineLobbyClient.getInstance();

        if ("ACCEPT".equals(action)) {
            client.accept(from);
        }

        if ("REFUSE".equals(action)) {
            client.refuse(from);
        }

        // Remover notificação
        try {
            NotificationManager nm =
                (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
            nm.cancel(1001);
        } catch (Exception ignored) {}
    }
}