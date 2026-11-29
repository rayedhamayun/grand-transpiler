public class Prog {
    static Object answer = null;

    static void decide(boolean yes) {
        answer = yes;
    }

    static String show() {
        if (answer == null) {
            return "undecided";
        }
        return (Boolean) answer ? "yes" : "no";
    }

    public static void run() {
        System.out.println(show());
        decide(true);
        System.out.println(show());
        decide(false);
        System.out.println(show());
    }
}
