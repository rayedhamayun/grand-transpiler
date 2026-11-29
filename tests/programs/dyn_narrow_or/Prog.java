public class Prog {
    static String big(Object v) {
        return !(v instanceof Integer) || (Integer) v > 100 ? "skip" : "keep " + v;
    }

    public static void run() {
        System.out.println(big(7));
        System.out.println(big(700));
        System.out.println(big("x"));
    }
}
