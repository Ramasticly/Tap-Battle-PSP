package com.namcobandaigames.dragonballtap.apk;

import android.app.AlertDialog;
import android.content.DialogInterface;
import android.os.Handler;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.io.PrintWriter;
import java.io.StringWriter;

public class Logue {

    public static boolean deuerro;

    static {
        deuerro = false;
    }

    public Logue() {
        super();
    }

    public static void StackTrace(Throwable e) {
        deuerro = true;

        // Captura o stack trace em texto
        StringWriter sw = new StringWriter();
        PrintWriter pw = new PrintWriter(sw);
        e.printStackTrace(pw);
        final String stack = sw.toString();

        // Também grava no arquivo de log
        texto(stack);

        // Mostra dialog na UI se houver Context disponível
        if (Utility.activ != null) {
            Handler h = new Handler(Utility.activ.getMainLooper());
            h.post(new Runnable() {
                @Override
                public void run() {
                    AlertDialog.Builder b = new AlertDialog.Builder(Utility.activ);
                    b.setTitle("Erro fatal");
                    b.setMessage(stack);
                    b.setCancelable(false);
                    b.setPositiveButton("OK", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int which) {
                            System.exit(1);
                        }
                    });
                    b.show();
                }
            });
        }
    }

    public static void texto(String s) {
        String dirPath = "/storage/emulated/0/Tap Battle/Logs";
        String filePath = dirPath + "/Gerais.txt";

        File dir = new File(dirPath);
        if (!dir.exists()) {
            dir.mkdirs();
        }

        FileWriter fw = null;
        try {
            fw = new FileWriter(new File(filePath), true);
            fw.write(s + "\n");
        } catch (IOException ignore) {
            // comportamento original: não altera deuerro aqui, só ignora
        } finally {
            if (fw != null) {
                try {
                    fw.close();
                } catch (IOException ignore) {
                }
            }
        }
    }

    public static void valor(String nome, int valor) {
        String dirPath = "/storage/emulated/0/Tap Battle/Logs";
        String filePath = dirPath + "/Gerais.txt";

        File dir = new File(dirPath);
        if (!dir.exists()) {
            dir.mkdirs();
        }

        FileWriter fw = null;
        try {
            fw = new FileWriter(new File(filePath), true);
            fw.write(nome + valor + ", \n");
        } catch (IOException ignore) {
            // comportamento original: não altera deuerro aqui, só ignora
        } finally {
            if (fw != null) {
                try {
                    fw.close();
                } catch (IOException ignore) {
                }
            }
        }
    }
}