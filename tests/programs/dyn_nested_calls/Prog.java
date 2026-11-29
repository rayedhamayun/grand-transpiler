public class Prog {
    static int inc(int x) {
        return x + 1;
    }

    static int dbl(int x) {
        return x * 2;
    }

    static String tag(int x) {
        return "v" + x;
    }

    public static void run() {
        System.out.println(tag(dbl(inc(4))));
        System.out.println(inc(dbl(inc(dbl(1)))));
    }
}
