public class Prog {
    static int scaled(Object x, Object factor) {
        if (x == null) {
            x = 10;
        }
        if (factor == null) {
            factor = 2;
        }
        return (Integer) x * (Integer) factor;
    }

    public static void run() {
        System.out.println(scaled(3, 3));
        System.out.println(scaled(null, 3));
        System.out.println(scaled(4, null));
        System.out.println(scaled(null, null));
    }
}
