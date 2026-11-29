public class Prog {
    static String small(Object v) {
        if (v instanceof Integer && (Integer) v < 10) {
            return "small " + v;
        }
        if (v instanceof String && ((String) v).length() < 3) {
            return "short " + v;
        }
        return "other";
    }

    public static void run() {
        Object v = 4;
        System.out.println(small(v));
        v = 40;
        System.out.println(small(v));
        v = "ab";
        System.out.println(small(v));
        v = "abcdef";
        System.out.println(small(v));
    }
}
