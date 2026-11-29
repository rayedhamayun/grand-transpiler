public class Prog {
    static String kind(Object v) {
        return v instanceof Integer ? "number " + ((Integer) v - 1)
                : v instanceof String ? "string " + v
                : "bool";
    }

    public static void run() {
        System.out.println(kind(10));
        System.out.println(kind("ten"));
        System.out.println(kind(true));
    }
}
