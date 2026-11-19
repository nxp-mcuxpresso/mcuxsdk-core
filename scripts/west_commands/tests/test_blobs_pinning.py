# Copyright 2025-2026 NXP
#
# SPDX-License-Identifier: Apache-2.0
#
# Tests for SHA pinning in 'west blobs' (update --publish, stamp, check
# --require-pinned). They use real local git repositories, with a bare repo
# as the 'origin', so the git behaviour is the real one.

import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import blobs as B  # noqa: E402
from fetchers.core import McuxBlobException  # noqa: E402
from fetchers.git import GitFetcher  # noqa: E402


def git(repo, *args):
    subprocess.run(
        ['git', '-C', str(repo), '-c', 'user.name=t', '-c', 'user.email=t@t', *args],
        check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


@pytest.fixture
def blob_repo(tmp_path):
    '''A blob-repo checkout whose origin is a bare repo; returns (checkout, bare).'''
    bare = tmp_path / 'origin.git'
    subprocess.run(['git', 'init', '-q', '--bare', '-b', 'main', str(bare)], check=True)
    checkout = tmp_path / 'blobs'
    subprocess.run(['git', 'clone', '-q', str(bare), str(checkout)], check=True,
                   stderr=subprocess.DEVNULL)
    git(checkout, 'checkout', '-q', '-B', 'main')
    (checkout / 'README').write_text('blob repo\n')
    git(checkout, 'add', '.')
    git(checkout, 'commit', '-q', '-m', 'init')
    git(checkout, 'push', '-q', 'origin', 'main')
    return checkout, bare


def make_src(tmp_path, name, content):
    f = tmp_path / 'sdk' / name
    f.parent.mkdir(parents=True, exist_ok=True)
    f.write_text(content)
    return f


def test_publish_commits_pushes_and_returns_head(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    sha, committed = B.blob_repo_publish(checkout, [(src, 'd/foo.bin')], 'add foo', push=True)
    assert committed
    assert B.SHA40_RE.match(sha)
    assert sha == B.blob_repo_head(checkout)
    assert B.blob_repo_is_pushed(checkout, sha)
    assert 'd/foo.bin' in B.blob_repo_files_at(checkout, sha)


def test_publish_without_push_is_not_pushed(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    sha, committed = B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add', push=False)
    assert committed
    assert not B.blob_repo_is_pushed(checkout, sha)


def test_publish_identical_bytes_commits_nothing(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    sha1, _ = B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add')
    sha2, committed = B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'again')
    assert not committed
    assert sha1 == sha2


def test_publish_refuses_preexisting_staged_changes(blob_repo, tmp_path):
    checkout, _ = blob_repo
    (checkout / 'other').write_text('x')
    git(checkout, 'add', 'other')
    src = make_src(tmp_path, 'foo.bin', 'v1')
    with pytest.raises(B.BlobRepoError, match='staged changes'):
        B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add')


def test_publish_refuses_path_escape(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    with pytest.raises(B.BlobRepoError, match='escapes'):
        B.blob_repo_publish(checkout, [(src, '../evil.bin')], 'add')


def test_stamp_entries_skips_paths_missing_at_commit():
    entries = [
        {'path': 'a', 'url': 'u', 'repo-path': 'a', 'revision': 'main'},
        {'path': 'b', 'url': 'u', 'repo-path': 'b', 'revision': 'main'},
        {'path': 'c', 'url': 'other', 'repo-path': 'c', 'revision': 'main'},
    ]
    sha = 'a' * 40
    changed, missing = B.stamp_entries(entries, 'u', sha, {'a'})
    assert (changed, missing) == (1, ['b'])
    assert entries[0]['revision'] == sha
    assert entries[1]['revision'] == 'main'   # missing: untouched
    assert entries[2]['revision'] == 'main'   # other url: untouched


def test_pinned_sha_survives_overwrite_and_delete_on_main(blob_repo, tmp_path):
    '''The point of pinning: main loses the file, the pinned SHA still fetches it.'''
    checkout, bare = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    sha, _ = B.blob_repo_publish(checkout, [(src, 'd/foo.bin')], 'add', push=True)

    (checkout / 'd' / 'foo.bin').write_text('v2')
    git(checkout, 'commit', '-qam', 'overwrite')
    git(checkout, 'rm', '-q', 'd/foo.bin')
    git(checkout, 'commit', '-qm', 'delete')
    git(checkout, 'push', '-q', 'origin', 'main')

    class W:
        topdir = str(tmp_path / 'top')

        def dbg(self, m):
            pass
    Path(W.topdir).mkdir()
    blob = {'url': f'file://{bare}', 'repo-path': 'd/foo.bin'}

    with pytest.raises(McuxBlobException):
        GitFetcher().fetch(W(), {**blob, 'revision': 'main'}, tmp_path / 'out_main')
    GitFetcher().fetch(W(), {**blob, 'revision': sha}, tmp_path / 'out_sha')
    assert (tmp_path / 'out_sha').read_text() == 'v1'


# ---- command level: stamp / check ---------------------------------------

class Stub(B.Blobs):
    '''Blobs with west plumbing replaced so subcommands run without a workspace.'''

    def __init__(self, manifests, checkout):
        super().__init__()
        self._m = manifests
        self._checkout = checkout
        self.msgs = []

    def discover_manifests(self, args):
        return self._m

    def _regen_find_blob_repo(self, module_name, manifest_url, explicit_map):
        return self._checkout

    def inf(self, m='', *a, **k):
        self.msgs.append(('inf', str(m)))

    def wrn(self, m='', *a, **k):
        self.msgs.append(('wrn', str(m)))

    def err(self, m='', *a, **k):
        self.msgs.append(('err', str(m)))

    def dbg(self, m='', *a, **k):
        pass

    def die(self, m='', *a, **k):
        raise SystemExit(str(m))


def args(**kw):
    base = dict(modules=[], blob_repo=[], revision=None, allow_unpushed=False,
                skip_missing=False, verify=False, dry_run=False, require_pinned=False)
    base.update(kw)
    return SimpleNamespace(**base)


def write_manifest(path, url, repo_paths, revision='main'):
    path.write_text(B.emit_mcux_blobs_yaml([
        {'path': f'sdk/{rp}', 'sha256': '0' * 64, 'fetcher': 'git', 'url': url,
         'repo-path': rp, 'revision': revision, 'type': 'img', 'version': '1.0',
         'description': rp} for rp in repo_paths]), encoding='utf-8')


def test_stamp_migrates_main_to_head_sha(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    sha, _ = B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add', push=True)
    mf = tmp_path / 'mcux_blobs.yml'
    write_manifest(mf, 'ssh://x/blobs.git', ['foo.bin'])
    cmd = Stub([('mod', tmp_path, mf)], checkout)
    cmd.stamp(args())
    entries = yaml.safe_load(mf.read_text())['blobs']
    assert [e['revision'] for e in entries] == [sha]


def test_stamp_refuses_unpushed_commit(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add', push=False)
    mf = tmp_path / 'mcux_blobs.yml'
    write_manifest(mf, 'ssh://x/blobs.git', ['foo.bin'])
    cmd = Stub([('mod', tmp_path, mf)], checkout)
    with pytest.raises(SystemExit, match='not on any remote'):
        cmd.stamp(args())
    assert yaml.safe_load(mf.read_text())['blobs'][0]['revision'] == 'main'
    cmd.stamp(args(allow_unpushed=True))
    assert B.SHA40_RE.match(yaml.safe_load(mf.read_text())['blobs'][0]['revision'])


def test_stamp_aborts_when_entry_missing_from_commit(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add', push=True)
    mf = tmp_path / 'mcux_blobs.yml'
    write_manifest(mf, 'ssh://x/blobs.git', ['foo.bin', 'never_committed.bin'])
    cmd = Stub([('mod', tmp_path, mf)], checkout)
    with pytest.raises(SystemExit, match='not in commit'):
        cmd.stamp(args())
    cmd.stamp(args(skip_missing=True))
    revs = {e['repo-path']: e['revision']
            for e in yaml.safe_load(mf.read_text())['blobs']}
    assert B.SHA40_RE.match(revs['foo.bin'])
    assert revs['never_committed.bin'] == 'main'


def test_stamp_verify_flags_branch_revisions(blob_repo, tmp_path):
    checkout, _ = blob_repo
    src = make_src(tmp_path, 'foo.bin', 'v1')
    B.blob_repo_publish(checkout, [(src, 'foo.bin')], 'add', push=True)
    mf = tmp_path / 'mcux_blobs.yml'
    write_manifest(mf, 'ssh://x/blobs.git', ['foo.bin'])
    cmd = Stub([('mod', tmp_path, mf)], checkout)
    with pytest.raises(SystemExit, match='problem'):
        cmd.stamp(args(verify=True))
    cmd.stamp(args())
    cmd.stamp(args(verify=True))   # pinned now: no problems, no exception


def test_update_publish_adds_entry_commits_pushes_and_pins(blob_repo, tmp_path):
    checkout, _ = blob_repo
    root = tmp_path / 'root'
    mdir = root / 'mod'
    mdir.mkdir(parents=True)
    # An already published blob seeds url/fetcher; its pin is the old 'main'.
    old = make_src(tmp_path, 'old.bin', 'old')
    B.blob_repo_publish(checkout, [(old, 'old.bin')], 'seed', push=True)
    mf = mdir / 'mcux_blobs.yml'
    write_manifest(mf, 'ssh://x/blobs.git', ['old.bin'])
    new = mdir / 'foo.bin'
    new.write_text('v1')

    cmd = Stub([('mod', mdir, mf)], checkout)
    cmd.prebuilt_root = lambda a: root
    cmd.update(args(modules=[str(new)], version=None, description=None,
                    click_through=False, type=None, publish=True, push=True,
                    message='add foo'))

    head = B.blob_repo_head(checkout)
    entries = {e['repo-path']: e for e in yaml.safe_load(mf.read_text())['blobs']}
    assert entries['foo.bin']['revision'] == head
    assert entries['old.bin']['revision'] == head        # whole url re-stamped
    assert B.blob_repo_is_pushed(checkout, head)
    assert 'foo.bin' in B.blob_repo_files_at(checkout, head)
    assert git_log_subject(checkout) == 'add foo'


def test_update_push_requires_publish(blob_repo, tmp_path):
    checkout, _ = blob_repo
    cmd = Stub([], checkout)
    with pytest.raises(SystemExit, match='--push only applies'):
        cmd.update(args(modules=['x'], version=None, description=None,
                        click_through=False, type=None, publish=False, push=True,
                        message=None))


def test_check_require_pinned_fails_on_branch_revision(tmp_path):
    f = tmp_path / 'x.bin'
    f.write_text('x')
    sha256 = B.sha256_of_file(f)
    blobs = [{'module': 'm', 'path': 'x.bin', 'abspath': f, 'status': B.BLOB_PRESENT,
              'fetcher': 'git', 'revision': 'main', 'sha256': sha256}]
    cmd = Stub([], None)
    cmd.get_blobs = lambda a: blobs
    cmd.check(args())                                  # warns only
    assert any(k == 'wrn' and 'not pinned' in m for k, m in cmd.msgs)
    with pytest.raises(SystemExit, match='not pinned'):
        cmd.check(args(require_pinned=True))
    blobs[0]['revision'] = 'a' * 40
    cmd.check(args(require_pinned=True))               # pinned: passes


def git_log_subject(repo):
    return subprocess.run(['git', '-C', str(repo), 'log', '-1', '--format=%s'],
                          check=True, stdout=subprocess.PIPE, text=True).stdout.strip()
