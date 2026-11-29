public class Prog {
    static String same(Object a, Object b) {
        return a.equals(b) ? "same" : "differ";
    }

    public static void run() {
        Object a = 1;
        Object b = 1;
        System.out.println(same(a, b));
        b = "1";
        System.out.println(same(a, b));
        a = "1";
        System.out.println(same(a, b));
        a = 2;
        b = 3;
        System.out.println(same(a, b) + " " + same((Integer) a + 1, b));
    }
}
