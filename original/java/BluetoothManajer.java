package com.namcobandaigames.dragonballtap.apk;

import android.bluetooth.BluetoothSocket;
import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.Socket;
import java.util.concurrent.atomic.AtomicBoolean;

public class BluetoothManajer {

    private static final String TAG = "BluetoothManajer";

    private static BluetoothManajer _instance;

    public static synchronized BluetoothManajer getInstance() {
        if (_instance == null) _instance = new BluetoothManajer();
        return _instance;
    }

    public static synchronized void clearInstance() {
        if (_instance != null) {
            try { _instance.dispose(); } catch (Exception ignored) {}
            _instance = null;
        }
    }
    
    // ============================================================
// UTILITÁRIOS DE LEITURA LE (Little Endian)
// ============================================================

/** Lê um inteiro (4 bytes) little-endian sem usar ByteBuffer. */
public static int readIntLE(byte[] b, int off) {
    return (b[off] & 0xFF)
         | ((b[off + 1] & 0xFF) << 8)
         | ((b[off + 2] & 0xFF) << 16)
         | ((b[off + 3] & 0xFF) << 24);
}

/** Lê um short (2 bytes) little-endian sem ByteBuffer. */
public static int readShortLE(byte[] b, int off) {
    return (b[off] & 0xFF) | ((b[off + 1] & 0xFF) << 8);
}

/** Lê um byte unsigned como int. */
public static int u8(byte b) {
    return b & 0xFF;
}



// ============================================================
// UTILITÁRIOS PARA PACOTE DE 90 BYTES (SEM ALTERAR PROTOCOLO)
// ============================================================

/** Verifica rapidamente se o buffer contém um pacote completo (90 bytes). */
public static boolean hasFullPacket(int length) {
    return length >= 90;
}

/** Retorna o tipo do pacote (primeiro byte). */
public static int getPacketType(byte[] pkt) {
    // cuidado: não validar null aqui para evitar Branch extra
    return pkt[0] & 0xFF;
}



// ============================================================
// FUNÇÕES PARA EXTRAÍR CAMPOS SEM AFETAR BTREV
// (usadas só se você quiser mover parsing depois)
// ============================================================

/** Lê TapX/TapY de 8 bytes (4 + 4) começando no offset. */
public static int readTapX(byte[] b, int off) {
    return readIntLE(b, off);
}
public static int readTapY(byte[] b, int off) {
    return readIntLE(b, off + 4);
}

/** Lê JoyTrig/Joy (também 8 bytes). */
public static int readJoyTrig(byte[] b, int off) {
    return readIntLE(b, off);
}
public static int readJoy(byte[] b, int off) {
    return readIntLE(b, off + 4);
}

/** Lê TouchesVal1 e Val2 (10 bytes por conjunto). */
public static int readTouchVal1(byte[] b, int off) {
    return readIntLE(b, off + 2);
}
public static int readTouchVal2(byte[] b, int off) {
    return readIntLE(b, off + 6);
}



// ============================================================
// PARSER LEVE — NÃO ALTERA O PROTOCOLO, SÓ AJUDA!
// NÃO altera o fluxo BTRev.
// NÃO grava em variáveis do jogo.
// Apenas extrai campos se você quiser usar externamente.
// ============================================================

/** Extrai CPURand de um pacote tipo 3. */
public static void extractCpuRand(byte[] pkt, int[] out3xShort) {
    // pkt[1..6] = 3 shorts LE
    int off = 1;
    out3xShort[0] = readShortLE(pkt, off);     off += 2;
    out3xShort[1] = readShortLE(pkt, off);     off += 2;
    out3xShort[2] = readShortLE(pkt, off);
}

/** Extrai eventFlag e eventValues de um pacote tipo 3. */
public static int extractEventFlag(byte[] pkt) {
    // após CPUrand, offset = 7 (1 + 2*3 + 1)
    return pkt[7] & 0xFF; 
}

public static void extractEventValues(byte[] pkt, int[] out3bytes) {
    // valores começam em offset 9 (1 + 6 + 1 + 1)
    int off = 9;
    out3bytes[0] = pkt[off]     & 0xFF;
    out3bytes[1] = pkt[off + 1] & 0xFF;
    out3bytes[2] = pkt[off + 2] & 0xFF;
}

    // === Ambos (Bluetooth ou TCP) ===
    private BluetoothSocket socketBt = null;
    private Socket socketTcp = null;

    private InputStream in;
    private OutputStream out;

    private volatile boolean isServer = false;

    private final Object readLock = new Object();
    private final Object writeLock = new Object();

    private final AtomicBoolean connected = new AtomicBoolean(false);
    private final AtomicBoolean stopRead = new AtomicBoolean(false);

    private ByteArrayOutputStream readBuffer = new ByteArrayOutputStream(1024);
    private volatile boolean bReadOK = false;
    private volatile int readSize = 0;
    private volatile byte[] lastSent = null;

    private Thread ioThread;

    private BluetoothManajer() {}

    // ================================================================
    // SET SOCKET — BLUETOOTH
    // ================================================================
    public synchronized void setSocket(BluetoothSocket sock, boolean server) {
        dispose();

        this.socketBt = sock;
        this.socketTcp = null;
        this.isServer = server;

        try {
            this.in = sock.getInputStream();
            this.out = sock.getOutputStream();
            connected.set(true);
        } catch (IOException e) {
            Log.e(TAG, "Falha ao obter streams BT", e);
            connected.set(false);
            safeCloseBt(sock);
            this.socketBt = null;
        }
    }

    // ================================================================
    // SET SOCKET — TCP ONLINE
    // ================================================================
    public synchronized void setSocket(Socket sock, boolean server) {
        dispose();

        this.socketTcp = sock;
        this.socketBt = null;
        this.isServer = server;

        try {
            this.in = sock.getInputStream();
            this.out = sock.getOutputStream();
            connected.set(true);
        } catch (IOException e) {
            Log.e(TAG, "Falha ao obter streams TCP", e);
            connected.set(false);
            safeCloseTcp(sock);
            this.socketTcp = null;
        }
    }

    // ================================================================
    // START — inicia a thread leitor
    // ================================================================
    public synchronized void start() {
        if (ioThread != null && ioThread.isAlive()) return;

        if (in == null) return;

        stopRead.set(false);

        ioThread = new Thread(new Runnable() {
            @Override public void run() { readerLoop(); }
        }, "IO-Thread");

        ioThread.setDaemon(true);
        ioThread.start();
    }

    public void ReadStop(boolean stop) { stopRead.set(stop); }

    // ================================================================
    // READER LOOP — funciona para BT e TCP
    // ================================================================
    private void readerLoop() {
        byte[] buf = new byte[1024];

        try {
            while (connected.get()) {

                if (stopRead.get()) {
                    try { Thread.sleep(10); } catch (Exception ignored) {}
                    continue;
                }

                boolean ok = false;

                if (socketBt != null) {
                    try { ok = socketBt.isConnected(); } catch (Exception ignored) {}
                } else if (socketTcp != null) {
                    try { ok = !socketTcp.isClosed(); } catch (Exception ignored) {}
                }

                if (!ok) break;

                int n = in.read(buf);
                if (n <= 0) break;

                synchronized (readLock) {
                    readBuffer.write(buf, 0, n);
                    readSize = readBuffer.size();
                    bReadOK = true;
                }
            }
        } catch (IOException ignored) {
        } finally {
            connected.set(false);
            safeCloseBt(socketBt);
            safeCloseTcp(socketTcp);
        }
    }

    public boolean isConnect() { return connected.get(); }
    public boolean isServer() { return isServer; }

    // ================================================================
    // WRITE
    // ================================================================
    public void setData(byte[] data) {
        if (data == null || data.length == 0) return;

        synchronized (writeLock) {
            try {
                if (out != null) {
                    out.write(data);
                    out.flush();
                    lastSent = data.clone();
                }
            } catch (IOException e) {
                connected.set(false);
            }
        }
    }

    // ================================================================
    // READ BUFFER
    // ================================================================
    public byte[] getData() {
        if (!bReadOK) return null;

        synchronized (readLock) {
            return readBuffer.toByteArray();
        }
    }

    public int getReadDataSize() { return readSize; }
    public byte[] getSendData() { return lastSent; }

    public void clearData() {
        synchronized (readLock) {
            readBuffer.reset();
            readSize = 0;
            bReadOK = false;
        }
    }

    public void reset() {
        clearData();
        lastSent = null;
    }

    // ================================================================
    // DISPOSE
    // ================================================================
    public synchronized void dispose() {

        stopRead.set(true);

        if (ioThread != null) {
            try { ioThread.interrupt(); } catch (Exception ignored) {}
            ioThread = null;
        }

        connected.set(false);

        safeCloseBt(socketBt);
        safeCloseTcp(socketTcp);

        socketBt = null;
        socketTcp = null;

        in = null;
        out = null;

        reset();
    }

    private static void safeCloseBt(BluetoothSocket s) {
        if (s == null) return;
        try { s.close(); } catch (Exception ignored) {}
    }

    private static void safeCloseTcp(Socket s) {
        if (s == null) return;
        try { s.close(); } catch (Exception ignored) {}
    }
}
