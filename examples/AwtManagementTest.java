import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.image.BufferedImage;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.lang.management.ManagementFactory;
import java.lang.management.MemoryMXBean;
import java.lang.management.OperatingSystemMXBean;
import java.lang.management.RuntimeMXBean;
import javax.imageio.ImageIO;

public class AwtManagementTest {
    public static void main(String[] args) throws Exception {
        System.out.println("=== ManagementFactory Test ===");
        RuntimeMXBean rt = ManagementFactory.getRuntimeMXBean();
        OperatingSystemMXBean os = ManagementFactory.getOperatingSystemMXBean();
        MemoryMXBean mem = ManagementFactory.getMemoryMXBean();
        System.out.println("VM          : " + rt.getVmName() + " " + rt.getVmVersion());
        System.out.println("OS          : " + os.getName() + " " + os.getArch() + " (" + os.getAvailableProcessors() + " CPUs)");
        System.out.println("Heap used   : " + (mem.getHeapMemoryUsage().getUsed() / 1024) + " KiB");
        System.out.println("Uptime      : " + rt.getUptime() + " ms");

        System.out.println("=== Headless AWT + ImageIO PNG Test ===");
        System.out.println("awt.headless: " + System.getProperty("java.awt.headless"));
        BufferedImage img = new BufferedImage(32, 32, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = img.createGraphics();
        g.setColor(new Color(0x11, 0x22, 0x33, 0xFF));
        g.fillRect(0, 0, 32, 32);
        g.setColor(new Color(0xAA, 0xBB, 0xCC, 0xFF));
        g.fillRect(8, 8, 16, 16);
        g.dispose();

        ByteArrayOutputStream out = new ByteArrayOutputStream();
        boolean ok = ImageIO.write(img, "png", out);
        byte[] pngBytes = out.toByteArray();
        System.out.println("PNG write   : ok=" + ok + ", bytes=" + pngBytes.length);

        BufferedImage decoded = ImageIO.read(new ByteArrayInputStream(pngBytes));
        int bg = decoded.getRGB(0, 0);
        int fg = decoded.getRGB(12, 12);
        System.out.printf("PNG decode  : %dx%d bg=0x%08X fg=0x%08X%n",
                decoded.getWidth(), decoded.getHeight(), bg, fg);

        if (bg != 0xFF112233 || fg != 0xFFAABBCC) {
            throw new AssertionError("Pixel mismatch!");
        }
        System.out.println("ALL TESTS PASSED!");
    }
}
