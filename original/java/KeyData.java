//
// Decompiled by Jadx - 989ms
//
package com.namcobandaigames.dragonballtap.apk;

public class KeyData {
    public static final int BUF_MAX = 10;
    int[] BaseX = new int[10];
    int[] BaseY = new int[10];
    int[] BeginTouch = new int[10];
    int[] ID = new int[10];
    int[] MoveX = new int[10];
    int[] MoveY = new int[10];
    int[] OldX = new int[10];
    int[] OldY = new int[10];
    int[] Space = new int[10];
    int[] SpeedX = new int[10];
    int[] SpeedY = new int[10];
    int[] X = new int[10];
    int[] Y = new int[10];

    public KeyData() {
        Init();
    }

    void Init() {
        for (int i = 0; i < 10; i++) {
            this.X[i] = 0;
            this.Y[i] = 0;
            this.Space[i] = 0;
            this.BeginTouch[i] = 0;
            this.ID[i] = -1;
        }
    }

    int GetSpace() {
        for (int i = 0; i < 10; i++) {
            if (this.ID[i] == -1) {
                return i;
            }
        }
        return -1;
    }

    int GetIndex(int i) {
        for (int i2 = 0; i2 < 10; i2++) {
            if (i == this.ID[i2]) {
                return i2;
            }
        }
        return -1;
    }

    void Set(int i, int i2, int i3, int i4) {
        int GetIndex = GetIndex(i4);
        if (GetIndex >= 0 || (GetIndex = GetSpace()) >= 0) {
            if (i3 != 0) {
                this.BaseX[GetIndex] = i;
                this.BaseY[GetIndex] = i2;
                this.OldX[GetIndex] = this.BaseX[GetIndex];
                this.OldY[GetIndex] = this.BaseY[GetIndex];
            } else {
                this.OldX[GetIndex] = this.X[GetIndex];
                this.OldY[GetIndex] = this.Y[GetIndex];
            }
            this.X[GetIndex] = i;
            this.Y[GetIndex] = i2;
            this.SpeedX[GetIndex] = this.X[GetIndex] - this.OldX[GetIndex];
            this.SpeedY[GetIndex] = this.Y[GetIndex] - this.OldY[GetIndex];
            this.MoveX[GetIndex] = this.X[GetIndex] - this.BaseX[GetIndex];
            this.MoveY[GetIndex] = this.Y[GetIndex] - this.BaseY[GetIndex];
            this.Space[GetIndex] = 1;
            this.ID[GetIndex] = i4;
            this.BeginTouch[GetIndex] = i3;
        }
    }

    void ClearBegin() {
        for (int i = 0; i < 10; i++) {
            this.BeginTouch[i] = 0;
        }
    }

    boolean isBeginTouch(int i) {
        int GetIndex = GetIndex(i);
        return GetIndex >= 0 && this.BeginTouch[GetIndex] != 0;
    }

    void Clear(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex >= 0) {
            this.BaseX[GetIndex] = 0;
            this.BaseY[GetIndex] = 0;
            this.X[GetIndex] = 0;
            this.Y[GetIndex] = 0;
            this.Space[GetIndex] = 0;
            this.BeginTouch[GetIndex] = 0;
            this.ID[GetIndex] = -1;
        }
    }

    int getX(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.X[GetIndex];
    }

    int getY(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.Y[GetIndex];
    }

    int getSpeedX(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.SpeedX[GetIndex];
    }

    int getSpeedY(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.SpeedY[GetIndex];
    }

    int getMoveX(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.MoveX[GetIndex];
    }

    int getMoveY(int i) {
        int GetIndex = GetIndex(i);
        if (GetIndex < 0) {
            return 0;
        }
        return this.MoveY[GetIndex];
    }
}
