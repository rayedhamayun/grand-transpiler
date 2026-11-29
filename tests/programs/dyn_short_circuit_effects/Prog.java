public class Prog {
    static int calls = 0;

    static boolean check(boolean result) {
        calls = calls + 1;
        return result;
    }

    public static void run() {
        Object yes = true;
        Object no = false;
        if ((Boolean) no && check(true)) {
            System.out.println("never");
        }
        if ((Boolean) yes || check(true)) {
            System.out.println("short");
        }
        if ((Boolean) yes && check(true)) {
            System.out.println("both");
        }
        System.out.println("calls " + calls);
    }
}
