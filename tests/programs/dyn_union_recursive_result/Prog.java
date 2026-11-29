public class Prog {
    static Object collatz(Object n, Object steps) {
        if ((Integer) n == 1) {
            return steps;
        }
        if ((Integer) steps > 15) {
            return "long";
        }
        return collatz((Integer) n % 2 == 0 ? (Integer) n / 2 : 3 * (Integer) n + 1, (Integer) steps + 1);
    }

    static String report(Object v) {
        return v instanceof Integer ? "steps " + v : "gave up (" + v + ")";
    }

    public static void run() {
        System.out.println(report(collatz(6, 0)));
        System.out.println(report(collatz(27, 0)));
        System.out.println(report(collatz(1, 0)));
        System.out.println(report(collatz(16, 0)));
    }
}
