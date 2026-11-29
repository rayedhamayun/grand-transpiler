public class Prog {
    static String same(Object a, Object b) {
        return a.equals(b) ? "same" : "different";
    }

    public static void run() {
        System.out.println(same(1, 1));
        System.out.println(same("x", "x"));
        System.out.println(same(1, 2));
        System.out.println(same("x", "y"));
    }
}
