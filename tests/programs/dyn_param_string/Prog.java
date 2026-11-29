public class Prog {
    static String wrap(String text, String edge) {
        return edge + text + edge;
    }

    public static void run() {
        System.out.println(wrap("core", "*"));
        System.out.println(wrap(wrap("x", "-"), "|"));
    }
}
