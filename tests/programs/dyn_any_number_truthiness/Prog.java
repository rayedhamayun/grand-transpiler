public class Prog {
    static String sign(Object v) {
        return (Integer) v != 0 ? ((Integer) v > 0 ? "positive" : "negative") : "zero";
    }

    public static void run() {
        System.out.println(sign(0));
        System.out.println(sign(4));
        System.out.println(sign(-2));
        Object n = 3;
        int steps = 0;
        while ((Integer) n != 0) {
            n = (Integer) n - 1;
            steps++;
        }
        System.out.println(steps + " " + n);
        Object left = 0;
        System.out.println((Integer) left != 0 ? left : 9);
    }
}
