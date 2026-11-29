public class Prog {
    static int answer = 0;

    static void decide(boolean yes) {
        answer = yes ? 1 : 2;
    }

    static String show() {
        if (answer == 0) {
            return "undecided";
        }
        return answer == 1 ? "yes" : "no";
    }

    public static void run() {
        System.out.println(show());
        decide(true);
        System.out.println(show());
        decide(false);
        System.out.println(show());
    }
}
