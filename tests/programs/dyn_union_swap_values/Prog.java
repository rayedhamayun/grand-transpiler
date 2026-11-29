public class Prog {
    static String show(Object v) {
        return v instanceof Integer ? "n" + v : "s" + v;
    }

    public static void run() {
        Object a = 1;
        Object b = "one";
        System.out.println(show(a) + " " + show(b));
        Object t = a;
        a = b;
        b = t;
        System.out.println(show(a) + " " + show(b));
        t = a;
        a = b;
        b = t;
        System.out.println(show(a) + " " + show(b));
    }
}
