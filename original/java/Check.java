package com.namcobandaigames.dragonballtap.apk;

public class Check {

    private static int[] valorx = new int[0];
    private static int[] valorok = new int[0];

    // ---- Helpers para adicionar ----
    public static void addx(int v) {
        valorx = addToArray(valorx, v);
    }

    public static void addok(int v) {
        valorok = addToArray(valorok, v);
    }

    // ---- Helpers para verificar ----
    public static boolean temx(int v) {
        return contains(valorx, v);
    }

    public static boolean taok(int v) {
        return contains(valorok, v);
    }

    // ---- Funções internas ----
    private static int[] addToArray(int[] arr, int v) {
        int[] novo = new int[arr.length + 1];
        System.arraycopy(arr, 0, novo, 0, arr.length);
        novo[arr.length] = v;
        return novo;
    }

    private static boolean contains(int[] arr, int v) {
        for (int x : arr) {
            if (x == v) return true;
        }
        return false;
    }
}