public class Prog {
    static String measure(Object v) {
        if (v instanceof String) {
            return "text " + v;
        }
        return "doubled " + ((Integer) v * 2);
    }

    public static void run() {
        System.out.println(measure("abc"));
        System.out.println(measure(8));
    }
}
