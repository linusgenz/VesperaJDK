public class HelloWorld {
    public static void main(String[] args) {
        System.out.println("Hello from OpenJDK 8 Zero on VesperaOS!");
        System.out.println("java.version = " + System.getProperty("java.version"));
        System.out.println("java.vm.name = " + System.getProperty("java.vm.name"));
        System.out.println("os.name      = " + System.getProperty("os.name"));
        System.out.println("os.arch      = " + System.getProperty("os.arch"));
        System.out.println("os.version   = " + System.getProperty("os.version"));
        if (args.length > 0) {
            System.out.print("args         =");
            for (int i = 0; i < args.length; i++) {
                System.out.print(" [" + args[i] + "]");
            }
            System.out.println();
        }
    }
}
