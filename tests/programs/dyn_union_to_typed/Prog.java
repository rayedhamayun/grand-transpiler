public class Prog {
    static int half(int n) {
        return n / 2;
    }

    public static void run() {
        Object v = "start";
        System.out.println(v);
        v = 30;
        int n = (Integer) v;
        System.out.println(half(n));
        System.out.println(half((Integer) v));
    }
}
