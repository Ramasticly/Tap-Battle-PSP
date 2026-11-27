package android.graphics;

import java.awt.image.BufferedImage;
import java.io.File;
import javax.imageio.ImageIO;

/**
 * Shim minimo para desktop. A biblioteca do Compiler (lib/global) chama
 * android.graphics.BitmapFactory pelo nome completo em SprBuilder/SprExtractor.readWebpDims,
 * apenas para ler as dimensoes de um .webp (Extras). Aqui so preenchemos outWidth/outHeight
 * quando o ImageIO conseguir ler o arquivo; senao ficam 0 e a biblioteca segue seu caminho
 * de "sem dimensoes". Os Extras (webp/mp4) estao fora do escopo do port.
 */
public final class BitmapFactory {
    private BitmapFactory() {}

    public static final class Options {
        public boolean inJustDecodeBounds;
        public int outWidth;
        public int outHeight;
    }

    public static Object decodeFile(String path, Options opts) {
        try {
            BufferedImage img = ImageIO.read(new File(path));
            if (img != null && opts != null) {
                opts.outWidth = img.getWidth();
                opts.outHeight = img.getHeight();
            }
        } catch (Exception ignored) {
            // formato nao suportado pelo ImageIO (ex.: webp): dimensoes ficam 0
        }
        return null;
    }
}
