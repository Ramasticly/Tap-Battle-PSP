package com.namcobandaigames.dragonballtap.apk;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.DialogInterface;
import android.os.Bundle;
import android.os.CountDownTimer;
import android.view.View;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.ListView;
import android.widget.Toast;

import java.util.List;

public class BtsearchActivity extends Activity {

    private ProgressDialog progress;

    private ArrayAdapter<String> adapter;
    private ListView list;
    private Button btRetry;

    private OnlineLobbyClient client;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.btsearch);

        list    = findViewById(R.id.nonPairedDeviceList);
        btRetry = findViewById(R.id.bt_retry);

        adapter = new ArrayAdapter<String>(this, android.R.layout.simple_list_item_1);
        list.setAdapter(adapter);

        client = OnlineLobbyClient.getInstance();

        // 🔥 NOVO — detectar desconexão automática
        client.setOnDisconnected(new Runnable() {
            @Override public void run() {
                Toast.makeText(BtsearchActivity.this,
                        "Conexão perdida do lobby!",
                        Toast.LENGTH_LONG
                ).show();
                finish(); // fecha a Activity ao perder o lobby
            }
        });

        client.requestList();

        // callback de lista
        client.setOnPlayerListUpdated(new Runnable() {
            @Override public void run() {
                reloadPlayerList();
            }
        });

        // clique em jogador → convite
        list.setOnItemClickListener(new android.widget.AdapterView.OnItemClickListener() {
            @Override
            public void onItemClick(android.widget.AdapterView<?> parent, View view,
                                    int position, long id) {

                String alvo = adapter.getItem(position);
                if (alvo != null) {
                    client.invite(alvo);
                    Toast.makeText(BtsearchActivity.this,
                            "Convite enviado!", Toast.LENGTH_SHORT).show();
                }
            }
        });

        // botão atualizar
        btRetry.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                client.requestList();
                reloadPlayerList();
                Toast.makeText(BtsearchActivity.this,
                        "Atualizando lista...", Toast.LENGTH_SHORT).show();
            }
        });

        showNicknameDialog();
    }

    //====================================================
    // NICKNAME
    //====================================================
    private void showNicknameDialog() {

        final android.widget.EditText input =
                new android.widget.EditText(this);

        input.setHint("Digite seu nickname");
        input.setSingleLine(true);

        new AlertDialog.Builder(this)
                .setTitle("Modo Online")
                .setMessage("Escolha um nickname:")
                .setView(input)
                .setCancelable(false)
                .setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    @Override public void onClick(DialogInterface dialog, int which) {

                        String nick = input.getText().toString().trim();

                        if (nick.length() < 3) {
                            Toast.makeText(BtsearchActivity.this,
                                    "Nickname deve ter pelo menos 3 letras.",
                                    Toast.LENGTH_SHORT).show();
                            showNicknameDialog();
                            return;
                        }

                        iniciarLobby(nick);
                    }
                }).show();
    }

    //====================================================
    // CONECTAR AO LOBBY
    //====================================================
    private void iniciarLobby(final String nick) {

        progress = new ProgressDialog(this);
        progress.setTitle("Online");
        progress.setMessage("Conectando ao lobby...");
        progress.setCancelable(false);
        progress.show();

        client.start(this, nick, "server.dbtapz.com.br", 5000);

        new CountDownTimer(2000, 300) {
            @Override public void onTick(long ms) {}

            @Override public void onFinish() {

                try { progress.dismiss(); } catch (Exception ignored){}

                if (!client.isConnected()) {
                    Toast.makeText(
                            BtsearchActivity.this,
                            "Falha ao conectar.",
                            Toast.LENGTH_LONG
                    ).show();
                    finish();
                    return;
                }

                client.requestList();
                reloadPlayerList();
            }
        }.start();
    }

    //====================================================
    // ATUALIZAR LISTA
    //====================================================
    private void reloadPlayerList() {

        List<String> players = client.getPlayers();

        adapter.clear();
        if (players != null) {
            for (String p : players) adapter.add(p);
        }
        adapter.notifyDataSetChanged();
    }

    //====================================================
    // BOTÃO VOLTAR → confirmar saída
    //====================================================
    @Override
    public void onBackPressed() {

        new AlertDialog.Builder(this)
                .setTitle("Sair do Modo Online")
                .setMessage("Deseja realmente sair do lobby?")
                .setCancelable(true)
                .setNegativeButton("Não", null)
                .setPositiveButton("Sim", new DialogInterface.OnClickListener() {
                    @Override public void onClick(DialogInterface dialog, int which) {
                        client.disconnect();
                        finish();
                    }
                }).show();
    }

    //====================================================
    // NÃO desconectar ao minimizar
    //====================================================
    @Override
    protected void onStop() {
        super.onStop();
        // Mantém conexão ativa
    }

    //====================================================
    // destroy → desconecta
    //====================================================
    @Override
    protected void onDestroy() {
        client.disconnect();
        super.onDestroy();
    }
}