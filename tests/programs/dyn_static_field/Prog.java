class Registry {
    static int total = 0;
    static String names = "";

    static void add(String name) {
        Registry.total = Registry.total + 1;
        Registry.names = Registry.names + name + ";";
    }
}

public class Prog {
    public static void run() {
        Registry.add("a");
        Registry.add("b");
        System.out.println(Registry.total);
        System.out.println(Registry.names);
    }
}
