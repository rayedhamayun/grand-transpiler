public class Prog {
    static int counter = 0;
    static String log = "";

    static void bump(int by) {
        counter += by;
        log = log + "+" + by;
    }

    public static void run() {
        bump(2);
        bump(5);
        bump(1);
        System.out.println(counter);
        System.out.println(log);
    }
}
