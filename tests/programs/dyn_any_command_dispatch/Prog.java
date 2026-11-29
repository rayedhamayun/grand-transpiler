public class Prog {
    static Object exec(Object cmd, Object arg) {
        if (cmd.equals("add")) {
            return (Integer) arg + 1;
        }
        if (cmd.equals("neg")) {
            return -(Integer) arg;
        }
        if (cmd.equals("say")) {
            return "said " + arg;
        }
        return null;
    }

    static String show(Object r) {
        return r == null ? "unknown" : "" + r;
    }

    public static void run() {
        System.out.println(show(exec("add", 4)));
        System.out.println(show(exec("neg", 4)));
        System.out.println(show(exec("say", 4)));
        System.out.println(show(exec("jump", 4)));
        Object r = exec("add", exec("neg", 10));
        System.out.println(show(r));
    }
}
