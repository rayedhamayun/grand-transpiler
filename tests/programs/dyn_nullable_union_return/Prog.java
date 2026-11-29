public class Prog {
    static Object pick(int n) {
        if (n == 0) {
            return null;
        }
        if (n == 1) {
            return "one";
        }
        return n;
    }

    public static void run() {
        for (int i = 0; i < 3; i++) {
            Object v = pick(i);
            if (v == null) {
                System.out.println("none");
            } else {
                System.out.println("got " + v);
            }
        }
    }
}
