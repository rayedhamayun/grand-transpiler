public class Prog {
    public static void run() {
        boolean ready = false;
        int tries = 0;
        while (!ready) {
            tries++;
            ready = tries >= 3;
        }
        System.out.println("tries " + tries);
        boolean flag = tries > 2;
        System.out.println(flag ? "flag on" : "flag off");
    }
}
