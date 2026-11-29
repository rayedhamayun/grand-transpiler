public class Prog {
    static String show(String value) {
        return "[" + value + "]";
    }

    public static void run() {
        System.out.println(show("" + 7));
        System.out.println(show("seven"));
        System.out.println(show("" + 7) + show("7"));
    }
}
