package com.namcobandaigames.dragonballtap.apk;

import android.app.Notification;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.os.Handler;
import android.os.Looper;
import android.widget.Toast;
import android.app.NotificationChannel;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.io.OutputStreamWriter;
import java.net.Socket;
import java.util.ArrayList;
import java.util.List;

public class OnlineLobbyClient {

    private static OnlineLobbyClient instance;

    public static synchronized OnlineLobbyClient getInstance() {
        if (instance == null) instance = new OnlineLobbyClient();
        return instance;
    }

    private Context ctx;
    private Handler ui;

    private Socket lobbySocket;
    private BufferedReader reader;
    private OutputStream writer;

    private volatile boolean running = false;
    private Thread readThread;

    private String nickname;
    private final List<String> onlinePlayers = new ArrayList<String>();

    private Runnable onMatchStart = null;
    private Runnable onPlayerListUpdated = null;
    private Runnable onDisconnected = null; // 🔥 NOVO

    public void setOnDisconnected(Runnable r) {
        this.onDisconnected = r;
    }

    private volatile boolean waitingLogin = false;
    private Thread pingThread = null;

    private static final int INVITE_NOTIFICATION_ID = 1001;
    private static final int RELAY_PORT = 7000;
    private static final String CHANNEL_ID = "online_lobby_channel";

    private OnlineLobbyClient() {
        ui = new Handler(Looper.getMainLooper());
    }

    public void setOnMatchStart(Runnable r) { this.onMatchStart = r; }
    public void setOnPlayerListUpdated(Runnable r) { this.onPlayerListUpdated = r; }

    public List<String> getPlayers() {
        synchronized (onlinePlayers) {
            return new ArrayList<String>(onlinePlayers);
        }
    }

    public boolean isConnected() {
        try {
            return running &&
                    lobbySocket != null &&
                    lobbySocket.isConnected() &&
                    !lobbySocket.isClosed();
        } catch (Exception e) { return false; }
    }

    private void criarNotificationChannel() {
        if (android.os.Build.VERSION.SDK_INT >= 26) {
            try {
                NotificationManager nm = (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);

                NotificationChannel ch = new NotificationChannel(
                        CHANNEL_ID,
                        "Convites Online",
                        NotificationManager.IMPORTANCE_HIGH
                );

                ch.setDescription("Notificações de convite de jogadores online");
                nm.createNotificationChannel(ch);

            } catch (Exception e) {
                Logue.texto("Erro ao criar canal: " + e.toString());
            }
        }
    }

    // ============================================================
    // START
    // ============================================================
    public void start(Context c, String nick, final String host, final int port) {
        this.ctx = c.getApplicationContext();
        criarNotificationChannel();
        this.nickname = nick;

        Thread t = new Thread(new Runnable() {
            @Override public void run() {
                try {
                    Logue.texto("Connecting to lobby " + host + ":" + port);

                    lobbySocket = new Socket(host, port);
                    lobbySocket.setSoTimeout(0);

                    reader = new BufferedReader(new InputStreamReader(lobbySocket.getInputStream(), "UTF-8"));
                    writer = lobbySocket.getOutputStream();

                    running = true;
                    synchronized (onlinePlayers) { onlinePlayers.clear(); }

                    waitingLogin = true;
                    send("LOGIN " + nickname);

                    startReaderLoop();
                    startPingLoop();

                } catch (Exception e) {
                    Logue.texto("Erro ao conectar: " + e.toString());
                    closeLobby();
                }
            }
        });

        t.setDaemon(true);
        t.start();
    }

    // ============================================================
    // READER LOOP
    // ============================================================
    private void startReaderLoop() {
        readThread = new Thread(new Runnable() {
            @Override public void run() {
                Logue.texto("ReaderLoop iniciado.");
                while (running) {
                    try {
                        String line = reader.readLine();
                        if (line == null) break; // servidor fechou
                        handleMessage(line.trim());
                    } catch (Exception e) {
                        Logue.texto("Erro no ReaderLoop: " + e.toString());
                        break;
                    }
                }
                Logue.texto("ReaderLoop encerrado.");
                closeLobby(); // 🔥 dispara evento de desconexão
            }
        });

        readThread.setDaemon(true);
        readThread.start();
    }

    // ============================================================
    // HANDLE MESSAGE
    // ============================================================
    private void handleMessage(String line) {
        Logue.texto("Servidor -> [" + line + "]");

        if (line.equals("LOGIN_PENDING")) return;

        if (line.startsWith("LOGIN_OK")) {
            waitingLogin = false;
            new Thread(new Runnable() {
                @Override public void run() {
                    try { Thread.sleep(150); } catch (Exception ignored) {}
                    requestList();
                }
            }).start();
            return;
        }

        if (line.startsWith("LOGIN_FAIL")) {
            waitingLogin = false;
            stopPingLoop();
            ui.post(new Runnable() {
                @Override public void run() {
                    Toast.makeText(ctx, "Nickname não disponível.", Toast.LENGTH_LONG).show();
                }
            });
            closeLobby();
            return;
        }

        if (line.equals("BEGIN_LIST")) {
            synchronized (onlinePlayers) { onlinePlayers.clear(); }
            return;
        }

        if (line.startsWith("PLAYER ")) {
            final String name = line.substring(7).trim();
            if (name.length() > 0) {
                synchronized (onlinePlayers) {
                    if (!onlinePlayers.contains(name)) {
                        onlinePlayers.add(name);
                    }
                }
            }
            return;
        }

        if (line.equals("END_LIST")) {
            if (onPlayerListUpdated != null) ui.post(onPlayerListUpdated);
            return;
        }

        if (line.startsWith("INVITE_FROM")) {
            final String from = line.substring(12).trim();
            ui.post(new Runnable() {
                @Override public void run() { showInviteNotification(from); }
            });
            return;
        }

        if (line.startsWith("START")) {
            final String matchId = line.substring(5).trim();
            new Thread(new Runnable() {
                @Override public void run() { connectToRelayMatch(matchId); }
            }).start();
            return;
        }

        if (line.equals("PONG")) {
            requestList();
            return;
        }
    }

    // ============================================================
    // SEND
    // ============================================================
    public synchronized void send(String msg) {
        try {
            if (writer != null) {
                writer.write((msg + "\n").getBytes("UTF-8"));
                writer.flush();
            }
        } catch (Exception e) {
            Logue.texto("Erro ao enviar: " + e.toString());
        }
    }
    
    public static boolean isServer = false;
    
  // invite / accept / refuse
    public void invite(final String target) {
    isServer = true;
        new Thread(new Runnable() {
            @Override public void run() { send("INVITE " + target); }
        }, "InviteSend").start();
    }

    public void accept(String from) {
    final String f = from;
    isServer = false;
    new Thread(new Runnable() {
        @Override public void run() { send("ACCEPT " + f); }
    }, "AcceptSend").start();
    clearInviteNotification();
}

    public void refuse(String from) {
    final String f = from;
    new Thread(new Runnable() {
        @Override public void run() { send("REFUSE " + f); }
    }, "RefuseSend").start();
    clearInviteNotification();
}


    // ============================================================
    // REQUEST LIST
    // ============================================================
    public void requestList() {
        new Thread(new Runnable() {
            @Override public void run() { send("LIST"); }
        }).start();
    }

    // ============================================================
    // PING LOOP
    // ============================================================
    private void startPingLoop() {
        if (pingThread != null && pingThread.isAlive()) return;

        pingThread = new Thread(new Runnable() {
            @Override public void run() {
                while (running) {
                    send("PING");
                    try { Thread.sleep(4000); } catch (Exception ignored) {}
                }
            }
        });

        pingThread.setDaemon(true);
        pingThread.start();
    }

    private void stopPingLoop() {
        try { pingThread.interrupt(); } catch (Exception ignored) {}
        pingThread = null;
    }

    // ============================================================
    // RELAY
    // ============================================================
    private void connectToRelayMatch(String matchId) {
        try {
            Socket relay = new Socket("server.dbtapz.com.br", RELAY_PORT);
            relay.setTcpNoDelay(true);

            PrintWriter pw = new PrintWriter(new OutputStreamWriter(relay.getOutputStream(), "UTF-8"), true);
            pw.println("JOIN " + matchId);

            BluetoothManajer.getInstance().setSocket(relay, isServer);
            BluetoothManajer.getInstance().start();

            if (onMatchStart != null) ui.post(onMatchStart);

        } catch (Exception e) {
            Logue.texto("Erro no Relay: " + e.toString());
        }
    }

    // ============================================================
    // NOTIFICAÇÕES
    // ============================================================
    private void showInviteNotification(String fromNick) {
        if (ctx == null) return;

        int flags = PendingIntent.FLAG_UPDATE_CURRENT;
        if (android.os.Build.VERSION.SDK_INT >= 31) flags |= PendingIntent.FLAG_IMMUTABLE;

        try {
            Intent accept = new Intent(ctx, InviteReceiver.class);
            accept.setAction("ACCEPT");
            accept.putExtra("nick", fromNick);
            PendingIntent acceptPI = PendingIntent.getBroadcast(ctx, 0, accept, flags);

            Intent refuse = new Intent(ctx, InviteReceiver.class);
            refuse.setAction("REFUSE");
            refuse.putExtra("nick", fromNick);
            PendingIntent refusePI = PendingIntent.getBroadcast(ctx, 1, refuse, flags);

            Notification.Builder b =
                    (android.os.Build.VERSION.SDK_INT >= 26)
                            ? new Notification.Builder(ctx, CHANNEL_ID)
                            : new Notification.Builder(ctx);

            b.setContentTitle("Convite recebido")
                    .setContentText("Jogador: " + fromNick)
                    .setSmallIcon(android.R.drawable.ic_dialog_info)
                    .addAction(android.R.drawable.ic_input_add, "Aceitar", acceptPI)
                    .addAction(android.R.drawable.ic_delete, "Recusar", refusePI)
                    .setAutoCancel(true);

            NotificationManager nm =
                    (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
            nm.notify(INVITE_NOTIFICATION_ID, b.build());

        } catch (Exception ignored) {}
    }

    private void clearInviteNotification() {
        try {
            NotificationManager nm =
                    (NotificationManager) ctx.getSystemService(Context.NOTIFICATION_SERVICE);
            nm.cancel(INVITE_NOTIFICATION_ID);
        } catch (Exception ignored) {}
    }

    // ============================================================
    // DISCONNECT
    // ============================================================
    public void disconnect() {
        stopPingLoop();
        closeLobby();
    }

    private void closeLobby() {
    boolean wasRunning = running;   // salva estado antes
    running = false;

    try { if (lobbySocket != null) lobbySocket.close(); } catch (Exception ignored) {}
    lobbySocket = null;
    reader = null;
    writer = null;
    waitingLogin = false;

    synchronized (onlinePlayers) { onlinePlayers.clear(); }

    if (wasRunning) {
        Logue.texto("Conexão finalizada — disparando onDisconnected()");
        if (onDisconnected != null) ui.post(onDisconnected);
    }
}
}