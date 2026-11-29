public class Prog {
    public static void run() {
        Object x = null;
        if (x == null) {
            System.out.println("empty");
        }
        x = 3;
        if (x != null) {
            System.out.println((Integer) x + 1);
        }
    }
}
